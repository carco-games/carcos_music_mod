#pragma once

#include "../context.hpp"
#include "miniaudio.h"

class ConfigHandler;
class TrackFile;
class Track;

class CarcoStream {
public:
    void configureStream(ConfigHandler* config, int64_t id, int64_t type);
    void initStream(TrackFile* track);
    bool initPlayback();
    void shutdownPlayback();
    void fadeOutStream(int64_t fadeTimeMs, float targetVolume);
    void checkFadeFinished();
    void checkVolume(ConfigHandler* config);
    bool checkTrackPlaying(int64_t id);

    // Helpers
    bool isPlaying() { return playing; }
private:
    static void streamCallback(ma_device* device, void* output, const void* input, ma_uint32 frameCount);
    void renderAudio(float* output, ma_uint32 frameCount);

    TrackFile* trackFileP;
    bool beginStream;
    bool stopStream;
    bool playbackEnabled;
    bool playing;
    int64_t streamID;
    int64_t streamType;
    bool allowFadeOut;
    bool fadeOut;
    bool fadeIn;
    int64_t fadeInTime;
    int64_t fadeOutTime;
    int64_t fadeElapsedMs;
    float fadeTargetVolume;
    bool pauseOnFadeOut;
    bool fadeComplete;
    float volume;
    float fadeStartVolume;
    int64_t loopStartPosMs;
    ma_device audioDevice;
    bool audioDeviceInitialized;
};