#include "../../include/config/config.hpp"
#include "Z2DxStream.hpp"
#include "Z2DxDecoder.hpp"

void Z2DxStream::configureStream(int64_t id, int64_t type) {
    streamID = id;
    streamType = type;

    TrackConfig& trackConfig = Z2DxGetTrackConfig(type, id);
    volume = Z2DxGetVolume(trackConfig) / 100;
    fadeStartVolume = volume;

    int64_t duration = Z2DxGetFadeInDurationMs(trackConfig);
    fadeInTimeMs = duration > 0 ? duration : 0;
    duration = Z2DxGetFadeOutDurationMs(trackConfig);
    fadeOutTimeMs = duration > 0 ? duration : 0;
    duration = Z2DxGetLoopStartPosMs(trackConfig);
    loopStartPosMs = duration > 0 ? duration : 0;
}

void Z2DxStream::configureMPStream(int64_t volume, bool loop, int64_t fadeTimeMs) {
    this->volume = static_cast<float>(volume) / 100.0f;
    fadeStartVolume = volume;
    fadeElapsedMs = 0;
    shouldLoop = loop;
}

void Z2DxStream::initPlayback(Z2DxTrackFile* trackFile) {
    endPlayback();

    playing = true;
    this->trackFile = trackFile;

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
    if (!playbackEnabled || !trackFile) {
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
                trackFile->decoder.seek(loopStartFrame);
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

void Z2DxStream::fadeOutStream(int64_t fadeTimeMs, float targetVolume) {
    if (playing && allowFadeOut) {
        fadeOut = true;
        fadeElapsedMs = 0;
        fadeStartVolume = volume;
        fadeOutTimeMs = fadeTimeMs;
        fadeTargetVolume = targetVolume;
    }
}

void Z2DxStream::endPlayback() {

}

void Z2DxStream::streamCallback(ma_device* device, void* output, const void* input, ma_uint32 frameCount) {
    auto* stream = static_cast<Z2DxStream*>(device->pUserData);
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
    if (stream->fadeOut) {
        const int64_t elapsedMs = static_cast<int64_t>(1000.0f * frameCount / device->sampleRate);
        stream->fadeElapsedMs += elapsedMs;

        const float fadeProgress = (std::min)(1.0f, static_cast<float>(stream->fadeElapsedMs) / static_cast<float>(stream->fadeOutTimeMs));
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