#include "config.hpp"
#include "Z2DxStreamMgr.hpp"
#include "Z2DxDecoder.hpp"
#include "Z2AudioLib/Z2AudioMgr.h"

static Z2DxStreamMgr g_streamMgr;

std::unique_ptr<Z2DxTrackFile> primaryTrack;
std::unique_ptr<Z2DxTrackFile> secondaryTrack;

void Z2DxStreamMgr::loadTrack(int64_t trackID, int64_t trackType, uint32_t demoID) {
    TrackConfig& trackConfig = Z2DxGetConfig().getTrackConfig(trackType, trackID);

    // Check if custom music should be played at all
    if (Z2DxGetPlayOriginal(trackConfig)) {
        mods::log::debug("Abort track load. PlayOriginal is true");
        return;
    }

    // Check if requested track is already playing
    if (primaryStream.checkTrackPlaying(trackID) || secondaryStream.checkTrackPlaying(trackID)) {
        return;
    }

    // Get filepath of track
    const std::string filePath = Z2DxGetFilepath(trackConfig);

    check(svc_file->check(mod_ctx, filePath.c_str()), "Accessing Track File");
    FileStreamHandle file{};
    check(svc_file->open(mod_ctx, filePath.c_str(), FILE_OPEN_READ, &file), "Opening file");
    uint64_t size{};
    const auto sizeResult = svc_file->size(mod_ctx, file, &size);
    svc_file->close(mod_ctx, file);
    check(sizeResult, "Reading file size");
    if (!size || size > 256u * 1024u * 1024u) {
        throw std::runtime_error{"Audio file is empty."};
    }

    auto next = std::make_unique<Z2DxTrackFile>();
    check(svc_file->read_all(mod_ctx, filePath.c_str(), &next->bytes), "Reading music");
    next->decoder.open({static_cast<const std::byte*>(next->bytes.data), next->bytes.size});
    next->location = filePath;

    if (!primaryStream.isPlaying()) {
        mods::log::debug("Initializing primary stream");
        primaryTrack = std::move(next);
        primaryStream.configureStream(trackID, trackType, demoID);
        primaryStream.initPlayback(primaryTrack.get());
    } else if (!secondaryStream.isPlaying()) {
        mods::log::debug("Initializing secondary stream");
        secondaryTrack = std::move(next);
        secondaryStream.configureStream(trackID, trackType, demoID);
        secondaryStream.initPlayback(secondaryTrack.get());
    }
}

void Z2DxStreamMgr::stopBgmMusic() {
    primaryStream.fadeOutStream(1000, 0.0f);
    secondaryStream.fadeOutStream(1000, 0.0f);
}

void Z2DxStreamMgr::stopDemoMusic(uint32_t demoID) {
    if (primaryStream.getDemoID() == demoID) {
        // mods::log::debug("Stopping cutscene music");
        primaryStream.fadeOutStream(3000, 0.0f);
        primaryStream.setDemoID(0);
    }

    if (secondaryStream.getDemoID() == demoID) {
        // mods::log::debug("Stopping cutscene music");
        secondaryStream.fadeOutStream(3000, 0.0f);
        secondaryStream.setDemoID(0);
    }
}

bool Z2DxStreamMgr::checkStreamPlaying(StreamType type) {
    switch (type) {
        case StreamType::PRIMARY:
            return primaryStream.isPlaying();

        case StreamType::SECONDARY:
            return secondaryStream.isPlaying();

        case StreamType::MUSIC_PLAYER:
            return musicPlayerStream.isPlaying();

        default:
            return false;
    }
}

bool Z2DxStreamMgr::checkDuck() {
    if (primaryStream.isPlaying()) {
        // Check track config 'duckOriginal' for current track playing in primary stream 
        if (Z2DxGetDuckOriginal(Z2DxGetTrackConfig(primaryStream.getStreamType(), primaryStream.getStreamID()))) {
            return true;
        }

        if (primaryStream.isPaused() && !secondaryStream.isPlaying()) {
            return false;
        }

        return true;
    }

    if (secondaryStream.isPlaying()) {
        if (secondaryStream.isPaused() && !primaryStream.isPlaying()) {
            return false;
        }

        return true;
    }

    return false;
}

void Z2DxStreamMgr::update() {
    TrackConfig& primaryConfig = Z2DxGetTrackConfig(primaryStream.getStreamType(), primaryStream.getStreamID());
    if (Z2DxGetVolume(primaryConfig) != primaryStream.getBaseVolume() && !primaryStream.getFadeOut()) {
        mods::log::debug("Updating volume");
        primaryStream.updateVolume(Z2DxGetVolume(primaryConfig));
    }

    if (primaryStream.getResetPending()) {
        primaryStream.reset();
    }

    TrackConfig& secondaryConfig = Z2DxGetTrackConfig(secondaryStream.getStreamType(), secondaryStream.getStreamID());
    if (Z2DxGetVolume(secondaryConfig) != secondaryStream.getBaseVolume() && !secondaryStream.getFadeOut()) {
        secondaryStream.updateVolume(Z2DxGetVolume(secondaryConfig));
    }

    if (secondaryStream.getFadeComplete()) {
        secondaryStream.reset();
    }

    if (!checkDuck()) {
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);
        Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(1.0f, 0);
    } else {
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(0.0f, 0);
        Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(0.0f, 0);
    }
}

void Z2DxStreamMgr::shutdown() {

}

Z2DxStreamMgr& Z2DxGetStreamMgr() {
    return g_streamMgr;
}

Z2DxStream& Z2DxGetMusicPlayerStream() {
    return g_streamMgr.getMusicPlayerStream();
}

Z2DxTrackFile* Z2DxGetMPTrackFile() {
    return g_streamMgr.getMusicPlayerStream().getTrackFile();
}

uint64_t Z2DxGetMPCurrentFrame() {
    return g_streamMgr.getMusicPlayerStream().getCurrentFrame();
}

bool Z2DxGetMPWrapped() {
    return g_streamMgr.getMusicPlayerStream().getWrapped();
}

void Z2DxSetMPWrapped(bool value) {
    g_streamMgr.getMusicPlayerStream().setWrapped(value);
}

bool Z2DxGetMPShouldLoop() {
    return g_streamMgr.getMusicPlayerStream().getShouldLoop();
}

void Z2DxSetMPShouldLoop(bool value) {
    g_streamMgr.getMusicPlayerStream().setShouldLoop(value);
}