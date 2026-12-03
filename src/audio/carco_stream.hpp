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
    void fadeToPause(int64_t fadeTimeMs);
    void fadeFromPause(int64_t fadeTimeMs);
    void checkFadeFinished();
    void checkVolume(ConfigHandler* config);
    bool checkTrackPlaying(int64_t id);
    void pausePlayback();
    void resumePlayback();

    // Helpers
    bool isPlaying() { return playing; }
    bool isPaused() { return paused; }
    TrackFile* getTrackFile() { return trackFileP; }
    void setTrackFile(TrackFile* track) { trackFileP = track; }
    int64_t getVolume() { return volume; } 
    void setVolume(int64_t value) { volume = value; }
    int64_t getPitch() { return pitch; }
    void setPitch(int64_t value) { pitch = value; }

    // Music player specific functions
    void close();
private:
    static void streamCallback(ma_device* device, void* output, const void* input, ma_uint32 frameCount);
    void renderAudio(float* output, ma_uint32 frameCount);

    TrackFile* trackFileP;
    bool beginStream;
    bool pauseStream;
    bool stopStream;
    bool playbackEnabled;
    bool playing;
    bool paused;
    int64_t streamID;
    int64_t streamType;
    bool allowFadeOut;
    bool fadeOut;
    bool fadeIn;
    bool pauseOnFade;
    int64_t fadeInTime;
    int64_t fadeOutTime;
    int64_t fadeElapsedMs;
    float fadeTargetVolume;
    bool pauseOnFadeOut;
    bool fadeComplete;
    int64_t volume;
    int64_t fadeStartVolume;
    int64_t loopStartPosMs;
    ma_device audioDevice;
    bool audioDeviceInitialized;
    int64_t pitch;
};