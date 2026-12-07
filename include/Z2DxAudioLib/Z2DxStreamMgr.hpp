#include "Z2DxStream.hpp"

enum class StreamType {
    /* 0x0 */ PRIMARY,
    /* 0x1 */ SECONDARY,
    /* 0x2 */ MUSIC_PLAYER,
};

class Z2DxTrackFile;

class Z2DxStreamMgr {
public:
    void loadTrack(int64_t trackID, int64_t trackType);
    void stopBgmMusic();
    bool checkStreamPlaying(StreamType type);
    bool checkDuck();
    void update();

    Z2DxStream& getMusicPlayerStream() { return musicPlayerStream; }
private:
    Z2DxStream primaryStream;
    Z2DxStream secondaryStream;
    Z2DxStream musicPlayerStream;
};

Z2DxStreamMgr& Z2DxGetStreamMgr();
Z2DxStream& Z2DxGetMusicPlayerStream();
Z2DxTrackFile* Z2DxGetMPTrackFile();