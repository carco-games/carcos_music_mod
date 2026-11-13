#pragma once

#include "../context.hpp"
#include "carco_stream.hpp"
#include "../defaults/track_metadata.hpp"
#include <mods/svc/file.h>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <atomic>

#include "miniaudio.h"

class ConfigHandler;
class Track;

enum StreamType {
    /* 0x0 */ PRIMARY,
    /* 0x1 */ SECONDARY,
};

class Decoder {
public:
    Decoder();
    ~Decoder();
    Decoder(const Decoder&) = delete;
    Decoder& operator=(const Decoder&) = delete;
    Decoder(Decoder&&) noexcept;
    Decoder& operator=(Decoder&&) noexcept;
    // The compressed bytes must remain alive until close(). Throws on unsupported or invalid data.
    void open(std::span<const std::byte> bytes);
    void close();
    uint32_t read(std::span<float> interleaved);
    bool seek(uint64_t frame);
    uint32_t sample_rate() const;
    uint32_t channels() const;
    uint64_t length_frames() const;
    const char* format_name() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

struct TrackFile {
    FileBuffer bytes = FILE_BUFFER_INIT;
    Decoder decoder{};
    std::string name, location;
    bool remembered{};
    uint32_t firstAudibleMs{};

    TrackFile() = default;

    TrackFile(const TrackFile&) = delete;
    TrackFile& operator=(const TrackFile&) = delete;

    TrackFile(TrackFile&& other) noexcept
        : bytes(other.bytes),
          decoder(std::move(other.decoder)),
          name(std::move(other.name)),
          location(std::move(other.location)),
          firstAudibleMs(other.firstAudibleMs),
          remembered(other.remembered)
    {
        other.bytes = FILE_BUFFER_INIT;
    }

    TrackFile& operator=(TrackFile&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        bytes = other.bytes;
        decoder = std::move(other.decoder);
        name = std::move(other.name);
        location = std::move(other.location);
        remembered = other.remembered;
        firstAudibleMs = other.firstAudibleMs;
        other.bytes = FILE_BUFFER_INIT;
        return *this;
    }

    ~TrackFile() {
        decoder.close();
        svc_file->free(mod_ctx, &bytes);
    }
};

struct AstClip {
    std::string name;
    uint32_t sampleRate{};
    uint32_t channels{};
    uint32_t startMs{};
    uint32_t endMs{};
    std::vector<float> samples;
};

class AudioHandler {
public:
    void initialize(ConfigHandler* config_handler);
    void loadTrack(int64_t trackID, int64_t trackType);
    // void stopPrimaryStream();
    ModResult update(ModError* error);
    bool checkDuck();
    void stopBgmMusic();
    ConfigHandler* getConfigHandler() { return configHandler; }
    bool getStopAllTrack() { return stopAllTracks; }
    void setStopAllTracks(bool value) { stopAllTracks = value; }

    // Miniaudio
    void renderPrimaryAudio(float* output, ma_uint32 frameCount);

    // Audio Playback Operations
    void resumeOriginalMusic();

    CarcoStream* getMusicPlayerStream() { return &musicPlayerStream; }
private:
    ConfigHandler* configHandler;
    CarcoStream primaryStream;
    CarcoStream secondaryStream;
    CarcoStream musicPlayerStream;
    bool stopAllTracks;

    // Miniaudio
    ma_device primaryAudioDevice{};
    bool primaryAudioDeviceInitialized = false;
    std::atomic<bool> primaryPlaybackEnabled{false};
    std::atomic<float> primaryVolume{1.0f};

    ma_device secondaryAudioDevice{};
    bool secondaryAudioDeviceInitialized = false;
    std::atomic<bool> secondaryPlaybackEnabled{false};
};

static void check(ModResult result, const char* operation) {
    if (result != MOD_OK) {
        throw std::runtime_error{
            std::string{operation} + " failed (" + std::to_string(result) + ")."};
    }
}