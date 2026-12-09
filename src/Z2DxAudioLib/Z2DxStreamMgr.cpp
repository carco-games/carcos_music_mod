#include "../../include/config/config.hpp"
#include <mods/svc/file.h>
#include "Z2DxStreamMgr.hpp"
#include "Z2DxDecoder.hpp"

IMPORT_SERVICE(FileService, svc_file);

static Z2DxStreamMgr g_streamMgr;

std::unique_ptr<Z2DxTrackFile> primaryTrack;
std::unique_ptr<Z2DxTrackFile> secondaryTrack;

void Z2DxStreamMgr::loadTrack(int64_t trackID, int64_t trackType) {
    TrackConfig& trackConfig = Z2DxGetConfig().getTrackConfig(trackType, trackID);

    // Check if custom music should be played at all
    if (Z2DxGetPlayOriginal(trackConfig)) {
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
        primaryStream.configureStream(trackID, trackType);
        primaryStream.initPlayback(primaryTrack.get());
    } else if (!secondaryStream.isPlaying()) {
        mods::log::debug("Initializing secondary stream");
        secondaryTrack = std::move(next);
        secondaryStream.configureStream(trackID, trackType);
        secondaryStream.initPlayback(secondaryTrack.get());
    }
}

void Z2DxStreamMgr::stopBgmMusic() {
    primaryStream.fadeOutStream(1000, 0.0f);
    secondaryStream.fadeOutStream(1000, 0.0f);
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
    TrackConfig& config = Z2DxGetConfig().getTrackConfig(primaryStream.getStreamType(), primaryStream.getStreamID());
    if (config.getVolume().value() != Z2DxGetStreamMgr().getPrimaryStream().getBaseVolume()) {
        Z2DxGetStreamMgr().getPrimaryStream().updateVolume(config.getVolume().value());
    }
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