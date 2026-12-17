#include "config.hpp"
#include "Z2DxStream.hpp"
#include "Z2DxDecoder.hpp"

void Z2DxStream::configureStream(int64_t id, int64_t type, uint32_t demoID) {
    setStreamInfo(id, type, demoID);

    TrackConfig& trackConfig = Z2DxGetTrackConfig(type, id);

    // Configure Volume
    baseVolume = Z2DxGetVolume(trackConfig);
    volume = static_cast<float>(baseVolume) / 100.0f;
    mods::log::debug("{} Stream: Volume: {}", streamRank, volume);

    // Configure Fade
    int64_t duration = Z2DxGetFadeInDurationMs(trackConfig);
    mods::log::debug("{} Stream: Fade in duration ms: {}", streamRank, duration);
    fadeInTimeMs = duration > 0 ? duration : 0;
    fadeIn = fadeInTimeMs != 0;
    if (fadeIn) {
        volume = 0.0f;
    }
    fadeStartVolume = volume;

    fadeOut = false;
    duration = Z2DxGetFadeOutDurationMs(trackConfig);
    mods::log::debug("{} Stream: Fade out duration ms: {}", streamRank, duration);
    fadeOutTimeMs = duration > 0 ? duration : 0;
    if (fadeOutTimeMs != 0) { // Calculate audio frame to begin fade out
        mods::log::debug("{} Stream: Calculating fade out begin frame", streamRank);
        const uint32_t sampleRate = trackFile->decoder.sample_rate();
        const uint64_t durationFrames = trackFile->decoder.length_frames();
        const uint64_t fadeDurationFrames = static_cast<uint64_t>(fadeOutTimeMs) * sampleRate / 1000;
        beginFadeOutFrame = durationFrames - fadeDurationFrames;
    }

    // Configure loop
    shouldLoop = Z2DxGetShouldLoop(trackConfig);
    mods::log::debug("{} Stream: Should Loop: {}", streamRank, shouldLoop);
    int64_t pos = Z2DxGetLoopStartPosMs(trackConfig);
    mods::log::debug("{} Stream: Loop start pos: {}", streamRank, pos);
    loopStartPosMs = pos > 0 ? pos : 0;
}

void Z2DxStream::configureMPStream(int64_t volume, bool loop, int64_t fadeInTimeMs, int64_t fadeOutTimeMs) {
    if (!trackFile) {
        return;
    }

    this->volume = volume / 100.0f;
    fadeStartVolume = this->volume;
    fadeElapsedMs = 0;
    this->fadeInTimeMs = fadeInTimeMs;
    fadeIn = fadeInTimeMs != 0;
    
    this->fadeOutTimeMs = fadeOutTimeMs;
    if (fadeOutTimeMs != 0) { // Calculate audio frame to begin fade out
        const uint32_t sampleRate = trackFile->decoder.sample_rate();
        const uint64_t durationFrames = trackFile->decoder.length_frames();
        const uint64_t fadeDurationFrames = static_cast<uint64_t>(fadeOutTimeMs) * sampleRate / 1000;
        beginFadeOutFrame = durationFrames - fadeDurationFrames;
    }

    shouldLoop = loop;
    wrapped = false;
    mods::log::debug("Configured MP Stream. Volume: {}", this->volume);
}

void Z2DxStream::initPlayback() {
    mods::log::debug("{} Stream: Initializing playback", streamRank);
    endPlayback();

    playing = true;
    currentFrame = 0;
    playbackEnabled = false;
    paused = false;

    if (!playback()) {
        playing = false;
        throw std::runtime_error("Failed to initialize stream playback");
    }
}

bool Z2DxStream::playback() {
    if (!trackFile) {
        mods::log::debug("trackFile is null");
        return false;
    }

    if (audioDeviceInitialized) {
        endPlayback();
    }

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = trackFile->decoder.channels();
    config.sampleRate = trackFile->decoder.sample_rate();
    config.dataCallback = streamCallback;
    config.pUserData = this;

    if (ma_device_init(nullptr, &config, &audioDevice) != MA_SUCCESS) {
        mods::log::debug("Failed to initialize miniaudio playback");
        return false;
    }

    audioDeviceInitialized = true;
    playbackEnabled = true;

    if (ma_device_start(&audioDevice) != MA_SUCCESS) {
        playbackEnabled = false;
        endPlayback();
        mods::log::debug("Failed to start miniaudio playback device");
        return false;
    }

    return true;
}

void Z2DxStream::renderAudio(float* output, ma_uint32 frameCount) {
    // mods::log::debug("Playback enabled: {}", playbackEnabled);
    // mods::log::debug("Volume: {}", volume);
    // mods::log::debug("Channels: {}", trackFile->decoder.channels());
    // mods::log::debug("Sample rate: {}", trackFile->decoder.sample_rate());
    if (!playbackEnabled || !trackFile) {
        // mods::log::debug("Filling samples with silence");
        const size_t sampleCount = static_cast<size_t>(frameCount) *
            (trackFile ? trackFile->decoder.channels() : 2);

        std::fill_n(output, sampleCount, 0.0f);
        return;
    }

    if (!allowFadeOut) {
        allowFadeOut = true;
    }

    const uint32_t channels = trackFile->decoder.channels();
    size_t framesRemaining = frameCount;
    size_t outputOffset = 0;

    const uint64_t loopStartFrame = static_cast<uint64_t>(loopStartPosMs) *
        trackFile->decoder.sample_rate() / 1000;

    try {
        while (framesRemaining > 0) {
            const uint32_t framesRead = trackFile->decoder.read(
                std::span<float>{output + outputOffset, framesRemaining * channels}
            );

            if (framesRead == 0) {
                if (!shouldLoop) {
                    if (!fadeOut) {
                        playbackEnabled = false;
                        resetPending = true;
                    }
                    break;
                }

                if (!trackFile->decoder.seek(loopStartFrame)) {
                    if (!fadeOut) {
                        playbackEnabled = false;
                    }
                    break;
                }

                wrapped = true;
                currentFrame = loopStartFrame;
                continue;
            }

            framesRemaining -= framesRead;
            outputOffset += static_cast<size_t>(framesRead) * channels;
            currentFrame += framesRead;

            // Check if fade out needs to begin
            if(!shouldLoop && !fadeOut && beginFadeOutFrame != 0 && currentFrame >= beginFadeOutFrame) {
                mods::log::debug("{} Stream: Automatic fade-out initialized", streamRank);
                fadeOut = true;
            }
        }
    } catch (...) {
        // std::fill_n(output, sampleCount, 0.0f);
        playbackEnabled = false;
    }
}

void Z2DxStream::fadeOutStream(float targetVolume, int64_t fadeTimeMs) {
    if (playing && allowFadeOut) {
        fadeOut = true;
        fadeElapsedMs = 0;
        fadeStartVolume = volume;
        fadeTargetVolume = targetVolume;
        if (fadeTimeMs != 0) {
            fadeOutTimeMs = fadeTimeMs;
        }

        mods::log::debug("{} Stream: Fade Initialized: Start: {:.4f}, Target: {:.4f}, Duration: {}", streamRank, fadeStartVolume, fadeTargetVolume, fadeOutTimeMs);
    }

    if (paused) {
        mods::log::debug("{} Stream: Stream was paused, so fadeOut immediately ends playback", streamRank);
        playbackEnabled = false;
        resetPending = true;
    }
}

void Z2DxStream::fadeInStream(int64_t fadeTimeMs, float targetVolume) {
    fadeIn = true;
    fadeTargetVolume = 1.0f;
    fadeElapsedMs = 0;
    fadeInTimeMs = fadeTimeMs;
    fadeStartVolume = 0.0f;
    fadeComplete = false;
}

void Z2DxStream::fadeToPause(int64_t fadeTimeMs) {
    if (playing) {
        mods::log::debug("{} Stream: Fading to pause", streamRank);
        fadeOut = true;
        pauseOnFadeOut = true;
        fadeElapsedMs = 0;
        fadeOutTimeMs = fadeTimeMs;
        fadeTargetVolume = 0.0f;
        fadeStartVolume = volume;
    }
}

void Z2DxStream::resumeStream(int64_t fadeInTimeMs) {
    mods::log::debug("{} Stream: Resuming stream", streamRank);
    paused = false;
    playing = true;
    playbackEnabled = true;
    fadeOut = false;
    fadeIn = true;
    fadeComplete = false;
    fadeElapsedMs = 0.0f;
    this->fadeInTimeMs = fadeInTimeMs;
    fadeStartVolume = 0.0f;
    fadeTargetVolume = static_cast<float>(baseVolume) / 100.0f;
    volume = 0.0f;
}

void Z2DxStream::endPlayback() {
    mods::log::debug("{} Stream: Ending playback", streamRank);
    playbackEnabled = false;
    playing = false;
    fadeComplete = false;

    if (audioDeviceInitialized) {
        ma_device_stop(&audioDevice);
        ma_device_uninit(&audioDevice);
        audioDeviceInitialized = false;
    }
}

void Z2DxStream::reset() {
    endPlayback();

    resetStreamInfo();

    isSubBgm = false;
    bgmStatus = -1;

    trackFile = nullptr;

    pitch = 0;
    
    // Reset volume
    baseVolume = 0;
    volume = 0.0f;
    fadeTargetVolume = fadeStartVolume = 0.0f;

    // Reset fade
    fadeElapsedMs = 0.0f;
    fadeOutTimeMs = fadeInTimeMs = 0;
    beginFadeOutFrame = 0;
    fadeIn = pauseOnFadeOut = fadeOut = allowFadeOut = false;

    // Reset loop
    loopStartPosMs = 0;
    wrapped = shouldLoop = false;

    // Reset position
    currentFrame = currentPos = 0;

    paused = false;

    move = false;
    moveTargetVolume = 0.0f;
    overrideVolumeUpdate = false;
    moveVolume = 0.0f;
    moveTimer = 0;

    resetPending = false;
}

void Z2DxStream::streamCallback(ma_device* device, void* output, const void*, ma_uint32 frameCount) {
    auto* stream = static_cast<Z2DxStream*>(device->pUserData);
    auto* out = static_cast<float*>(output);

    // mods::log::debug(
    //     "Callback: paused={}, playing={}, enabled={}, volume={:.3f}, fadeIn={}, fadeOut={}",
    //     stream->paused,
    //     stream->playing,
    //     stream->playbackEnabled,
    //     stream->volume,
    //     stream->fadeIn,
    //     stream->fadeOutc
    // );

    size_t sampleCount = static_cast<size_t>(frameCount) * device->playback.channels;

    if (!stream) {
        return;
    }
    
    if (stream->paused) {
        std::fill_n(out, sampleCount, 0.0f);
        return;
    }

    if (stream) {
        stream->renderAudio(static_cast<float*>(output), frameCount);
    }

    float volume = stream->volume;
    if (stream->fadeOut || stream->fadeIn) {
        // mods::log::debug("Fading out");
        const float elapsedMs = 1000.0f * static_cast<float>(frameCount) / device->sampleRate;
        stream->fadeElapsedMs += elapsedMs;

        const float fadeDurationMs = stream->fadeOut ? stream->fadeOutTimeMs : stream->fadeInTimeMs;
        const float fadeProgress = std::clamp(static_cast<float>(stream->fadeElapsedMs) / fadeDurationMs, 0.0f, 1.0f);
        volume = stream->fadeStartVolume + (stream->fadeTargetVolume - stream->fadeStartVolume) * fadeProgress;
        stream->volume = volume;

        if (fadeProgress >= 1.0f) {
            volume = stream->fadeTargetVolume;
            stream->volume = volume;

            if (stream->fadeOut) {
                // When fading out to silence, check if stream needs to be paused or reset
                if (stream->fadeTargetVolume == 0.0f) {
                    stream->fadeComplete = true;
                    stream->fadeOut = false;

                    if (stream->pauseOnFadeOut) {
                        stream->paused = true;
                        stream->playing = false;
                        stream->pauseOnFadeOut = false;
                    } else {
                        stream->resetPending = true;
                    }
                }
            } else {
                stream->fadeIn = false;
                stream->fadeComplete = true;
            }
        }
    } else {
        stream->fadeElapsedMs = 0;
    }

    for (ma_uint32 i = 0; i < frameCount * device->playback.channels; ++i) {
        out[i] *= volume;
    }
}