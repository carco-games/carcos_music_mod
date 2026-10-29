#pragma once

#include "../context.hpp"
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
    void loadPrimaryTrack(std::string filepath, int64_t trackID, int64_t trackType);
    void stopPrimaryStream();
    void stopTracks();
    ModResult update(ModError* error);
    static void extractAstClips(std::vector<AstClip>& baseAstClips, std::string_view name);
    void testAstDecoding(std::string filepath);
    ConfigHandler* getConfigHandler() { return configHandler; }
    Track* getPrimaryTrack();

    enum TrackType {
        /* 0x0 */ TRACK_GeneralArea,
        /* 0x1 */ TRACK_Dungeon,
        /* 0x2 */ TRACK_Boss,
    };

    #define TRACK_SETTERS_GETTERS(type)                                                 \
        bool getStart##type##Track() { return start##type##Track; }                     \
        void setStart##type##Track(bool value) { start##type##Track = value; }          \
        bool getStop##type##Track() { return stop##type##Track; }                       \
        void setStop##type##Track(bool value) { stop##type##Track = value; }            \
        bool get##type##TrackPlaying() { return type##TrackPlaying; }                   \
        void set##type##TrackPlaying(bool value) { type##TrackPlaying = value; }        \
        int64_t get##type##TrackID() { return type##TrackID; }                          \
        void set##type##TrackID(int64_t trackID) { type##TrackID = trackID; }           \
        int64_t get##type##TrackType() { return type##TrackType; }                      \
        void set##type##TrackType(int64_t trackType) { type##TrackType = trackType; }

    TRACK_SETTERS_GETTERS(Primary);
    TRACK_SETTERS_GETTERS(Secondary);
    TRACK_SETTERS_GETTERS(Ast);

    bool getStopAllTrack() { return stopAllTracks; }
    void setStopAllTracks(bool value) { stopAllTracks = value; }

    static void check(ModResult result, const char* operation) {
        if (result != MOD_OK) {
            throw std::runtime_error{
                std::string{operation} + " failed (" + std::to_string(result) + ")."};
        }
    }

    bool getAllowFadeOut() { return allowFadeOut; }

    // Miniaudio
    bool initializePrimaryPlayback();
    void shutdownPlayback();
    void setVolume(int64_t value) {
        value = std::clamp<int64_t>(value, 0, 100);
        volume.store(static_cast<float>(value) / 100.0f);
    }

    // Audio Playback Operations
    void fadeOutPrimary(int64_t fade_time_ms, float target_volume);
    void resumeOriginalMusic();
private:
    ConfigHandler* configHandler;

    bool startPrimaryTrack;
    bool stopPrimaryTrack;
    bool PrimaryTrackPlaying;
    int64_t PrimaryTrackID;
    int64_t PrimaryTrackType;
    bool PrimaryTrackFadeOut;
    int64_t PrimaryTrackFadeOutTime;
    float PrimaryTrackFadeOutTargetVolume;
    bool PrimaryFadeFinished;

    bool startSecondaryTrack;
    bool stopSecondaryTrack;
    bool SecondaryTrackPlaying;
    int64_t SecondaryTrackID;
    int64_t SecondaryTrackType;

    bool startAstTrack;
    bool stopAstTrack;
    bool AstTrackPlaying;
    int64_t AstTrackID;
    int64_t AstTrackType;

    bool allowFadeOut{false};
    bool stopAllTracks;

    // Miniaudio
    static void dataCallback(ma_device* device, void* output, const void* input, ma_uint32 frameCount);
    void renderAudio(float* output, ma_uint32 frameCount);
    ma_device audioDevice{};
    bool audioDeviceInitialized = false;
    std::atomic<bool> primaryPlaybackEnabled{false};
    std::atomic<float> volume{1.0f};
};