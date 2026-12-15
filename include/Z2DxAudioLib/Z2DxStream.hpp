#include "../context.hpp"
#include "miniaudio.h"

class Z2DxTrackFile;

// class StreamHeader {
// public:
//     StreamHeader() = default;
//     StreamHeader(int64_t id, int64_t type)
//         : streamID(id),
//           streamType(type),
//           isDemoTrack(false),
//           demoID(0) {}

    // void setStreamInfo(int64_t id, int64_t type, int64_t demoID) {
    //     streamID = id;
    //     streamType = type;
    //     isDemoTrack = demoID != 0;
    //     this->demoID = demoID;
    // }

    // void resetStreamInfo() {
    //     streamID = 0;
    //     streamType = 0;
    //     isDemoTrack = false;
    //     demoID = 0;
    // }

    // int64_t getStreamID() const { return streamID; }
    // int64_t getStreamType() const { return streamType; }
    // int64_t getDemoID() const { return demoID; }
// protected:
//     int64_t streamID;
//     int64_t streamType;
//     bool isDemoTrack;
//     int64_t demoID;
// };

class Z2DxStream {
public:
    void configureStream(int64_t id, int64_t type, uint32_t demoID = 0);
    void configureMPStream(int64_t volume, bool loop, int64_t fadeInTimeMs, int64_t fadeOutTimeMs);
    void initPlayback();
    bool playback();
    void renderAudio(float* output, ma_uint32 frameCount);
    void fadeOutStream(float targetVolume, int64_t fadeTimeMs = 0);
    void fadeInStream(int64_t fadeTimeMs, float targetVolume);
    void fadeToPause(int64_t fadeTimeMs);
    void resumeStream(int64_t fadeInTimeMs);
    void endPlayback();
    void reset();

    // Playing
    bool isPlaying() { return playing; }
    void setPlaying(bool value) { playing = value; }

    bool isPaused() { return paused; }
    bool checkTrackPlaying(int64_t id) { return id == streamID && playing ? true : false; }

    // Demo ID
    void setDemoID(uint32_t id) { demoID = id; }

    // Volume
    int64_t getBaseVolume() { return baseVolume; }
    float getVolume() { return volume; }
    void setVolume(float value) { volume = value; }
    void updateVolume(int64_t newBaseVolume) {
        baseVolume = newBaseVolume;
        volume = static_cast<float>(baseVolume) / 100.0f;
    }

    int64_t getStreamID() const { return streamID; }
    int64_t getStreamType() const { return streamType; }
    int64_t getDemoID() const { return demoID; }

    void setStreamInfo(int64_t id, int64_t type, int64_t demoID) {
        streamID = id;
        streamType = type;
        isDemoTrack = demoID != 0;
        this->demoID = demoID;
    }

    void resetStreamInfo() {
        streamID = 0;
        streamType = 0;
        // isDemoTrack = false;
        // demoID = 0;
    }

    // Pitch
    int64_t getPitch() { return pitch; }
    void setPitch(int64_t value) { pitch = value; }

    // Track File
    Z2DxTrackFile* getTrackFile() { return trackFile; }
    void setTrackFile(Z2DxTrackFile* track) { trackFile = track; }

    // Current Frame
    uint64_t getCurrentFrame() { return currentFrame; }

    // Should Loop
    bool getShouldLoop() { return shouldLoop; }
    void setShouldLoop(bool value) { shouldLoop = value; }

    // Wrapped
    bool getWrapped() { return wrapped; }
    void setWrapped(bool value) { wrapped = value; }

    // Fade
    bool getFadeOut() { return fadeOut; }
    bool getFadeIn() { return fadeIn; }

    // Fade Complete
    bool getFadeComplete() { return fadeComplete; };
    void setFadeComplete(bool value) { fadeComplete = value; }

    // Fade Time Ms
    int64_t getFadeOutTimeMs() { return fadeOutTimeMs; }
    int64_t getFadeInTimeMs() { return fadeInTimeMs; }

    // Fade Elapsed Ms
    float getFadeElapsedMs() { return fadeElapsedMs; }

    // Reset
    bool getResetPending() { return resetPending; }
private:
    static void streamCallback(ma_device* device, void* output, const void* input, ma_uint32 frameCount);

    int64_t streamID;
    int64_t streamType;
    bool isDemoTrack;
    int64_t demoID;
    Z2DxTrackFile* trackFile;
    int64_t baseVolume;
    float volume;
    float fadeStartVolume;
    float fadeTargetVolume;
    int64_t fadeOutTimeMs;
    int64_t fadeInTimeMs;
    uint64_t beginFadeOutFrame;
    float fadeElapsedMs;
    int64_t loopStartPosMs;
    uint64_t currentPos;
    int64_t pitch;
    uint64_t currentFrame{0};
    ma_device audioDevice;
    bool audioDeviceInitialized;
    bool playing;
    bool playbackEnabled;
    bool paused;
    bool allowFadeOut;
    bool fadeOut;
    bool fadeIn;
    bool fadeComplete;
    bool pauseOnFadeOut{false};
    bool shouldLoop;
    bool wrapped{false};
    bool resetPending{false};
};