#include "Z2DxStream.hpp"

enum class StreamType {
    /* 0x0 */ PRIMARY,
    /* 0x1 */ SECONDARY,
    /* 0x2 */ MUSIC_PLAYER,
};

class Z2DxTrackFile;

class Z2DxStreamMgr {
public:
    void loadTrack(int64_t trackID, int64_t trackType, uint32_t demoID = 0, uint32_t originalID = -1);
    void stopBgmMusic();
    void stopDemoMusic(uint32_t demoID);
    bool checkStreamPlaying(StreamType type);
    void checkDuck();
    void update();
    void shutdown();

    Z2DxStream& getPrimaryStream() { return primaryStream; }
    Z2DxStream& getSecondaryStream() { return secondaryStream; }
    Z2DxStream& getMusicPlayerStream() { return musicPlayerStream; }
    Z2DxStream* getStreamByIDAndType(int64_t id, int64_t type);
    Z2DxStream* getZantBattleStream();

    int64_t getBgmStatus() { return bgmStatus; }
    void setBgmStatus(int64_t value) { bgmStatus = value; }

    uint32_t getCurrentlyFadingOgBgmID() { return currentlyFadingOgBgmID; }
    void setCurrentlyFadingOgBgmID(uint32_t value) { currentlyFadingOgBgmID = value; }
    uint32_t getCurrentlyFadingOgSubBgmID() { return currentlyFadingOgSubBgmID; }
    void setCurrentlyFadingOgSubBgmID(uint32_t value) { currentlyFadingOgSubBgmID = value; }

    bool getDuckDemoTrack() { return duckDemoTrack; }
    void setDuckDemoTrack(bool value) { duckDemoTrack = value; }

    int64_t getPendingDemoID() { return pendingDemoID; }
    void setPendingDemoID(int64_t value) { pendingDemoID = value; }
private:
    Z2DxStream primaryStream;
    Z2DxStream secondaryStream;
    Z2DxStream musicPlayerStream;
    int64_t bgmStatus{-1};
    uint32_t currentlyFadingOgBgmID{UINT32_MAX};
    uint32_t currentlyFadingOgSubBgmID{UINT32_MAX};
    bool duckDemoTrack{false};
    int64_t pendingDemoID{-1};
};

Z2DxStreamMgr& Z2DxGetStreamMgr();
Z2DxStream& Z2DxGetMusicPlayerStream();

Z2DxTrackFile* Z2DxGetMPTrackFile();
uint64_t Z2DxGetMPCurrentFrame();
bool Z2DxGetMPWrapped();
void Z2DxSetMPWrapped(bool value);
bool Z2DxGetMPShouldLoop();
void Z2DxSetMPShouldLoop(bool value);
int64_t Z2DxGetBgmStatus();
void Z2DxSetBgmStatus(int64_t value);
