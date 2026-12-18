#include "config.hpp"
#include "../hooks/hooks.hpp"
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

    auto next = std::make_unique<Z2DxTrackFile>();
    check(svc_file->read_all(mod_ctx, filePath.c_str(), &next->bytes), "Reading music");
    next->decoder.open({static_cast<const std::byte*>(next->bytes.data), next->bytes.size});
    next->location = filePath;

    if (!primaryStream.isPlaying() && !primaryStream.isPaused()) {
        mods::log::debug("Initializing primary stream");
        primaryTrack = std::move(next);
        primaryStream.setStreamRank("Primary");
        primaryStream.setTrackFile(primaryTrack.get());
        primaryStream.configureStream(trackID, trackType, demoID);
        primaryStream.initPlayback();
    } else if (!secondaryStream.isPlaying() && !secondaryStream.isPaused()) {
        mods::log::debug("Initializing secondary stream");
        secondaryTrack = std::move(next);
        secondaryStream.setStreamRank("Secondary");
        secondaryStream.setTrackFile(secondaryTrack.get());
        secondaryStream.configureStream(trackID, trackType, demoID);
        secondaryStream.initPlayback();
    }
}

void Z2DxStreamMgr::stopBgmMusic() {
    primaryStream.fadeOutStream(0.0f);
    secondaryStream.fadeOutStream(0.0f);
}

void Z2DxStreamMgr::stopDemoMusic(uint32_t demoID) {
    // If Demo30_01B and set to not loop, let automatic fade out take precedence
    if (primaryStream.getDemoID() == D_ID_30_01B && !primaryStream.getShouldLoop()) {
        return;
    }
    if (secondaryStream.getDemoID() == D_ID_30_01B && !secondaryStream.getShouldLoop()) {
        return;
    }

    if (primaryStream.getDemoID() == demoID) {
        // mods::log::debug("Stopping cutscene music");
        primaryStream.fadeOutStream(0.0f, 3000);
        primaryStream.setDemoID(0);
    }

    if (secondaryStream.getDemoID() == demoID) {
        // mods::log::debug("Stopping cutscene music");
        secondaryStream.fadeOutStream(0.0f, 3000);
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

void Z2DxStreamMgr::checkDuck() {
    bool duck = false;

    if (primaryStream.isPaused() && !secondaryStream.isPlaying()) {
        // mods::log::debug("Primary stream is paused and secondary stream is not playing");
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);
        Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(1.0f, 0);
        return;
    } else if (secondaryStream.isPaused() && !primaryStream.isPlaying()) {
        // mods::log::debug("Secondary stream is paused and primary stream is not playing");
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);
        Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(1.0f, 0);
        return;
    }

    u32 crossFadeFrames = 0;
    // If primary stream is fading and secondary stream is not playing, crossfade in original audio
    if ((primaryStream.getFadeOut() || primaryStream.getFadeIn()) && !secondaryStream.isPlaying() && !primaryStream.getFadeComplete()) {
        if (primaryStream.getStreamID() == BOSS_GANON_PHASE_1 || primaryStream.getStreamID() == BOSS_GANON_WARP) {
            crossFadeFrames = 15;
        }
        // const bool fadingOut = primaryStream.getFadeOut();
        // const float fadeDuration = fadingOut ? static_cast<float>(primaryStream.getFadeOutTimeMs()) : static_cast<float>(primaryStream.getFadeInTimeMs());
        // if (fadeDuration <= 0.0f) {
        //     // const float originalVolume = fadingOut ? 1.0f : 0.0f;
        //     // Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(originalVolume, 0);
        //     // Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(originalVolume, 0);
        //     return;
        // }

        // const float fadeProgress = std::clamp(
        //     primaryStream.getFadeElapsedMs() / fadeDuration, 0.0f, 1.0f
        // );

        // mods::log::debug("Primary stream is fading in or out and secondary stream is not playing. Setting original audio volume to 1.0f");
        // const float originalVolume = fadingOut ? fadeProgress : 1.0f - fadeProgress;
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, crossFadeFrames);
        Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(1.0f, crossFadeFrames);
        return;
    }

    // If secondary stream is fading out and primary stream is not playing, crossfade in original audio
    if ((secondaryStream.getFadeOut() || secondaryStream.getFadeIn()) && !primaryStream.isPlaying() && !secondaryStream.getFadeComplete()) {
        if (secondaryStream.getStreamID() == BOSS_GANON_PHASE_1 || secondaryStream.getStreamID() == BOSS_GANON_WARP) {
            crossFadeFrames = 15;
        }
        // const bool fadingOut = secondaryStream.getFadeOut();
        // const float fadeDuration = fadingOut ? static_cast<float>(secondaryStream.getFadeOutTimeMs()) : static_cast<float>(secondaryStream.getFadeInTimeMs());
        // if (fadeDuration <= 0.0f) {
        //     // const float originalVolume = fadingOut ? 1.0f : 0.0f;
        //     // Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(originalVolume, 0);
        //     // Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(originalVolume, 0);
        //     return;
        // }

        // const float fadeProgress = std::clamp(
        //     secondaryStream.getFadeElapsedMs() / fadeDuration, 0.0f, 1.0f
        // );

        // mods::log::debug("Secondary stream is fading in or out and primary stream is not playing. Setting original audio volume to 1.0f");
        // const float originalVolume = fadingOut ? fadeProgress : 1.0f - fadeProgress;
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, crossFadeFrames);
        Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(1.0f, crossFadeFrames);
        return;
    }

    // if ((primaryStream.isPlaying() && primaryStream.getFadeIn()) || (secondaryStream.isPlaying() && secondaryStream.getFadeIn())) {
    //     duck = true;
    // } else {
    //     if (primaryStream.isPlaying()) {
    //         duck |= Z2DxGetDuckOriginal(Z2DxGetTrackConfig(primaryStream.getStreamType(), primaryStream.getStreamID()));
    //     }

    //     if (secondaryStream.isPlaying()) {
    //         duck |= Z2DxGetDuckOriginal(Z2DxGetTrackConfig(secondaryStream.getStreamType(), secondaryStream.getStreamID()));
    //     }
    // }

    // // If original audio is playing and primary stream is fading in, crossfade audio
    // if (primaryStream.getFadeIn() && !secondaryStream.isPlaying() && !primaryStream.getFadeComplete()) {

    // }

    if (primaryStream.isPlaying()) {
        // Check track config 'duckOriginal' for current track playing in primary stream 
        if (Z2DxGetDuckOriginal(Z2DxGetTrackConfig(primaryStream.getStreamType(), primaryStream.getStreamID()))) {
            // mods::log::debug("DuckOriginal track config is set to true");
            duck = true;
        }

        if (primaryStream.isPaused() && !secondaryStream.isPlaying()) {
            duck = false;
        } else {
            duck = true;
        }
    }

    if (secondaryStream.isPlaying()) {
        if (Z2DxGetDuckOriginal(Z2DxGetTrackConfig(secondaryStream.getStreamType(), secondaryStream.getStreamID()))) {
            duck = true;
        }

        if (secondaryStream.isPaused() && !primaryStream.isPlaying()) {
            duck = false;
        } else {
            duck = true;
        }
    }

    if (duck) {
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(0.0f, 0);
        Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(0.0f, 0);
    } else {
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);
        Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(1.0f, 0);
    }

    // return false;
}

void Z2DxStreamMgr::update() {
    TrackConfig& primaryConfig = Z2DxGetTrackConfig(primaryStream.getStreamType(), primaryStream.getStreamID());
    if (Z2DxGetVolume(primaryConfig) != primaryStream.getBaseVolume() && !primaryStream.getFadeOut() && !primaryStream.getOverrideVolumeUpdate()) {
        mods::log::debug("Updating volume");
        primaryStream.updateVolume(Z2DxGetVolume(primaryConfig));
    }

    if (primaryStream.getResetPending()) {
        mods::log::debug("Resetting primary stream");
        primaryStream.reset();
    }

    TrackConfig& secondaryConfig = Z2DxGetTrackConfig(secondaryStream.getStreamType(), secondaryStream.getStreamID());
    if (Z2DxGetVolume(secondaryConfig) != secondaryStream.getBaseVolume() && !secondaryStream.getFadeOut() && !secondaryStream.getOverrideVolumeUpdate()) {
        secondaryStream.updateVolume(Z2DxGetVolume(secondaryConfig));
    }

    if (secondaryStream.getResetPending()) {
        mods::log::debug("Resetting secondary stream");
        secondaryStream.reset();
    }

    checkDuck();

    if (primaryStream.getMove()) {
        const int64_t moveTimer = primaryStream.getMoveTimer();
        if (moveTimer != 0) {
            primaryStream.setMoveTimer(moveTimer - 1);
            const float progress = std::clamp(1.0f - static_cast<float>(moveTimer - 1) / static_cast<float>(primaryStream.getMoveTime()), 0.0f, 1.0f);
            primaryStream.setVolume(std::lerp(primaryStream.getMoveVolume(), primaryStream.getMoveTargetVolume(), progress));
        } else {
            primaryStream.setVolume(primaryStream.getMoveTargetVolume());
        }
    }

    if (secondaryStream.getMove()) {
        const int64_t moveTimer = secondaryStream.getMoveTimer();
        if (moveTimer != 0) {
            secondaryStream.setMoveTimer(moveTimer - 1);
            const float progress = std::clamp(1.0f - static_cast<float>(moveTimer - 1) / static_cast<float>(secondaryStream.getMoveTime()), 0.0f, 1.0f);
            secondaryStream.setVolume(std::lerp(secondaryStream.getMoveVolume(), secondaryStream.getMoveTargetVolume(), progress));
        } else {
            secondaryStream.setVolume(secondaryStream.getMoveTargetVolume());
        }
    }

    // if (!checkDuck()) {
    //     mods::log::debug("Playing original audio");
        // Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);
        // Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(1.0f, 0);
    // } else {
    //     mods::log::debug("Ducking original audio");
        // Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(0.0f, 0);
        // Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(0.0f, 0);
    // }
}

void Z2DxStreamMgr::shutdown() {
    primaryStream.endPlayback();
    secondaryStream.endPlayback();
    musicPlayerStream.endPlayback();
}

Z2DxStream* Z2DxStreamMgr::getStreamByIDAndType(int64_t id, int64_t type) {
    // mods::log::debug("Looking up stream with type: {} and ID: {}", type, id);
    // mods::log::debug("Current Primary Stream Info: Type: {} | ID: {}", primaryStream.getStreamType(), primaryStream.getStreamID());
    if (primaryStream.getStreamType() == type && primaryStream.getStreamID() == id) {
        return &primaryStream;
    }

    // mods::log::debug("Current Secondar Stream Info: Type: {} | ID: {}", secondaryStream.getStreamType(), secondaryStream.getStreamID());
    if (secondaryStream.getStreamType() == type && secondaryStream.getStreamID() == id) {
        return &secondaryStream;
    }

    return nullptr;
}

Z2DxStream* Z2DxStreamMgr::getZantBattleStream() {
    if (primaryStream.getStreamID() == BOSS_ZANT_PHASE_1 || primaryStream.getStreamID() == BOSS_ZANT_PHASE_2 ||
        primaryStream.getStreamID() == BOSS_ZANT_PHASE_3 || primaryStream.getStreamID() == BOSS_ZANT_PHASE_4 ||
        primaryStream.getStreamID() == BOSS_ZANT_PHASE_5) {
        return &primaryStream;
    }

    if (secondaryStream.getStreamID() == BOSS_ZANT_PHASE_1 || secondaryStream.getStreamID() == BOSS_ZANT_PHASE_2 ||
        secondaryStream.getStreamID() == BOSS_ZANT_PHASE_3 || secondaryStream.getStreamID() == BOSS_ZANT_PHASE_4 ||
        secondaryStream.getStreamID() == BOSS_ZANT_PHASE_5) {
        return &secondaryStream;
    }

    return nullptr;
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

int64_t Z2DxGetBgmStatus() {
    return g_streamMgr.getBgmStatus();
}

void Z2DxSetBgmStatus(int64_t value) {
    g_streamMgr.setBgmStatus(value);
}