#include "carco_stream.hpp"
#include "audio_handler.hpp"
#include "../config/config.hpp"

void CarcoStream::configureStream(ConfigHandler* config, int64_t id, int64_t type) {
    streamID = id;
    streamType = type;
    Track* track = config->getTrack(type, id);

    volume = track->getVolume() / 100;
    fadeStartVolume = volume;
    fadeElapsedMs = 0;

    if (track->getFadeInDurationMs() > 0) {
        fadeIn = true;
        fadeInTime = track->getFadeInDurationMs();
    }

    if (track->getFadeOutDurationMs() > 0) {
        fadeOut = true; // I think this might cause a bug? Not sure
        fadeOutTime = track->getFadeOutDurationMs();
    }

    if (track->getLoopStartPosMs() > 0) {
        loopStartPosMs = track->getLoopStartPosMs();
        mods::log::debug("Setting loop start pos to: {}", loopStartPosMs);
    } else {
        loopStartPosMs = 0;
    }
}

void CarcoStream::initStream(TrackFile* trackFile) {
    shutdownPlayback();

    playing = true;
    trackFileP = trackFile;

    if (!initPlayback()) {
        playing = false;
        throw std::runtime_error{"Failed to initialize stream playback"};
    }
}

bool CarcoStream::initPlayback() {
    if (!trackFileP) {
        mods::log::debug("trackFileP is null");
        return false;
    }

    if (audioDeviceInitialized) {
        shutdownPlayback();
    }

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = trackFileP->decoder.channels();
    config.sampleRate = trackFileP->decoder.sample_rate();
    config.dataCallback = streamCallback;
    config.pUserData = this;

    mods::log::debug(
        "Initializing playback: channels={}, sampleRate={}",
        config.playback.channels,
        config.sampleRate
    );

    // ma_result result = ma_device_init(nullptr, &config, &audioDevice);
    // if (result != MA_SUCCESS) {
    //     printf(
    //         "Failed to initialize miniaudio playback: {} ({})",
    //         ma_result_description(result),
    //         result
    //     );
    //     return false;
    // }

    if (ma_device_init(nullptr, &config, &audioDevice) != MA_SUCCESS) {
        mods::log::debug("Failed to initialize miniaudio playback");
        return false;
    }

    audioDeviceInitialized = true;
    playbackEnabled = true;

    // if (result != MA_SUCCESS) {
    //     printf(
    //         "Failed to start miniaudio playback device: {} ({})",
    //         ma_result_description(result),
    //         result
    //     );

    //     playbackEnabled = false;
    //     shutdownPlayback();
    //     return false;
    // }

    if (ma_device_start(&audioDevice) != MA_SUCCESS) {
        playbackEnabled = false;
        shutdownPlayback();
        mods::log::debug("Failed to start miniaudio playback device");
        return false;
    }

    return true;
}

void CarcoStream::shutdownPlayback() {
    if (playing) {
        playbackEnabled = false;

        if (audioDeviceInitialized) {
            ma_device_uninit(&audioDevice);
            audioDeviceInitialized = false;
        }

        allowFadeOut = false;
        playing = false;
    }
}

void CarcoStream::fadeOutStream(int64_t fadeTimeMs, float targetVolume) {
    if (playing && allowFadeOut) {
        fadeOut = true;
        fadeElapsedMs = 0;
        fadeStartVolume = volume;
        fadeOutTime = fadeTimeMs;
        fadeTargetVolume = targetVolume;
    }
}

void CarcoStream::fadeToPause(int64_t fadeTimeMs) {
    if (playing && allowFadeOut) {
        fadeOut = true;
        pauseOnFade = true;
        fadeOutTime = fadeTimeMs;
        fadeTargetVolume = 0.0f;
    }
}

void CarcoStream::fadeFromPause(int64_t fadeTimeMs) {
    if (!playing || !paused) {
        return;
    }

    paused = false;
    fadeTargetVolume = volume;
    volume = 0.0f;

    // fadeElapsedMs = 0;
    // fadeOutTime = 
}

void CarcoStream::checkFadeFinished() {
    if (fadeComplete) {
        fadeComplete = false;
        if (!pauseOnFade) {
            mods::log::debug("Shutting down playback");
            shutdownPlayback();
            playing = false;
        } else {
            paused = true;
            pauseOnFade = false;
        }
    }
}

void CarcoStream::checkVolume(ConfigHandler* config) {
    Track* track = config->getTrack(streamType, streamID);
    int64_t newVolume = track->getVolume() / 100;
    if (newVolume != volume && !(fadeOut || fadeIn)) {
        volume = newVolume;
    }
}

bool CarcoStream::checkTrackPlaying(int64_t id) {
    if (id == streamID && playing) {
        return true;
    }

    return false;
}

void CarcoStream::streamCallback(ma_device* device, void* output, const void*, ma_uint32 frameCount) {
    auto* stream = static_cast<CarcoStream*>(device->pUserData);
    auto* out = static_cast<float*>(output);

    size_t sampleCount = static_cast<size_t>(frameCount) * device->playback.channels;
    
    if (stream->paused) {
        std::fill_n(out, sampleCount, 0.0f);
        return;
    }

    if (stream) {
        stream->renderAudio(static_cast<float*>(output), frameCount);
    }

    float volume = stream->volume;
    static int64_t fadeElapsedMs = 0;
    if (stream->fadeOut) {
        const int64_t elapsedMs = static_cast<int64_t>(1000.0f * frameCount / device->sampleRate);
        stream->fadeElapsedMs += elapsedMs;

        const float fadeProgress = std::min(1.0f, static_cast<float>(stream->fadeElapsedMs) / static_cast<float>(stream->fadeOutTime));
        volume = stream->fadeStartVolume + (stream->fadeTargetVolume - stream->fadeStartVolume) * fadeProgress;
        stream->volume = volume;

        if (fadeProgress >= 1.0f) {
            volume = stream->fadeTargetVolume;
            if (stream->fadeTargetVolume == 0.0f) {
                stream->fadeComplete = true;
                stream->fadeOut = false;
            }
        }
    } else {
        stream->fadeElapsedMs = 0;
    }

    for (ma_uint32 i = 0; i < frameCount * device->playback.channels; ++i) {
        out[i] *= volume;
    }
}

void CarcoStream::renderAudio(float* output, ma_uint32 frameCount) {
    if (!playbackEnabled || !trackFileP) {
        const size_t sampleCount = static_cast<size_t>(frameCount) *
            (trackFileP ? trackFileP->decoder.channels() : 2);

        std::fill_n(output, sampleCount, 0.0f);
        return;
    }

    if (!allowFadeOut) {
        allowFadeOut = true;
    }

    const uint32_t channels = trackFileP->decoder.channels();
    size_t framesRemaining = frameCount;
    size_t outputOffset = 0;

    const uint64_t loopStartFrame = static_cast<uint64_t>(loopStartPosMs) *
        trackFileP->decoder.sample_rate() / 1000;

    try {
        while (framesRemaining > 0) {
            const uint32_t framesRead = trackFileP->decoder.read(
                std::span<float>{output + outputOffset, framesRemaining * channels}
            );

            if (framesRead == 0) {
                trackFileP->decoder.seek(loopStartFrame);
                continue;
            }

            framesRemaining -= framesRead;
            outputOffset += static_cast<size_t>(framesRead) * channels;
        }
    } catch (...) {
        // std::fill_n(output, sampleCount, 0.0f);
        playbackEnabled = false;
    }
}
