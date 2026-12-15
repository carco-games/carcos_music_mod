#include "Z2DxStream.hpp"

enum class StreamType {
    /* 0x0 */ PRIMARY,
    /* 0x1 */ SECONDARY,
    /* 0x2 */ MUSIC_PLAYER,
};

class Z2DxTrackFile;

class Z2DxStreamMgr {
public:
    void loadTrack(int64_t trackID, int64_t trackType, uint32_t demoID = 0);
    void stopBgmMusic();
    void stopDemoMusic(uint32_t demoID);
    bool checkStreamPlaying(StreamType type);
    void checkDuck();
    void update();
    void shutdown();

    Z2DxStream& getPrimaryStream() { return primaryStream; }
    Z2DxStream& getMusicPlayerStream() { return musicPlayerStream; }
    Z2DxStream* getStreamByIDAndType(int64_t id, int64_t type);
private:
    Z2DxStream primaryStream;
    Z2DxStream secondaryStream;
    Z2DxStream musicPlayerStream;
};

Z2DxStreamMgr& Z2DxGetStreamMgr();
Z2DxStream& Z2DxGetMusicPlayerStream();

// Music Player Functions
Z2DxTrackFile* Z2DxGetMPTrackFile();
uint64_t Z2DxGetMPCurrentFrame();
bool Z2DxGetMPWrapped();
void Z2DxSetMPWrapped(bool value);
bool Z2DxGetMPShouldLoop();
void Z2DxSetMPShouldLoop(bool value);
