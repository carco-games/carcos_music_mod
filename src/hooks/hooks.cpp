#include "hooks.hpp"
#include "mods/hook.hpp"
#include "mods/svc/hook.hpp"
#include "mods/svc/log.hpp"
#include "Z2AudioLib/Z2SeqMgr.h"
#include "Z2AudioLib/Z2SceneMgr.h"
#include "Z2AudioLib/Z2SoundMgr.h"
#include "Z2AudioLib/Z2LinkMgr.h"
#include "Z2AudioLib/Z2StatusMgr.h"
#include "m_Do/m_Do_audio.h"

IMPORT_SERVICE(HookService, svc_hook);

// Globals
HooksManager* g_hooks;
bool g_isCustomMusicPlaying = false;

DEFINE_HOOK(&Z2SeqMgr::bgmStart, BgmStart);
DEFINE_HOOK(&Z2SeqMgr::bgmStop, BgmStop);
DEFINE_HOOK(&Z2SeqMgr::subBgmStart, SubBgmStart);
DEFINE_HOOK(&Z2SeqMgr::bgmStreamPlay, BgmStreamPlay);
DEFINE_HOOK(&Z2SeqMgr::changeBgmStatus, ChangeBgmStatus);

#define REPLACE_AREA_TRACK(bgmID, areaID)                                       \
    case bgmID:                                                                 \
        if (!configHandler->getGeneralAreaTrack(areaID)->getPlayOriginal()) {   \
            if (!g_hooks->getConfigHandler()->getStartTrack()) {                \
                g_hooks->getConfigHandler()->setStartTrack(true);               \
                g_hooks->getConfigHandler()->setTrackID(areaID);                \
                g_hooks->getConfigHandler()->setTrackType(                      \
                    ConfigHandler::TrackType::TRACK_GENERAL_AREA);              \
            }                                                                   \
        }                                                                       \
        break;

#define REPLACE_DUNGEON_TRACK(bgmID, areaID)                                    \
    case bgmID:                                                                 \
        if (!configHandler->getDungeonTrack(areaID)->getPlayOriginal()) {       \
            if (!g_hooks->getConfigHandler()->getStartTrack()) {                \
                g_hooks->getConfigHandler()->setStartTrack(true);               \
                g_hooks->getConfigHandler()->setTrackID(areaID);                \
                g_hooks->getConfigHandler()->setTrackType(                      \
                    ConfigHandler::TrackType::TRACK_DUNGEON);                   \
            }                                                                   \
        }                                                                       \
        break;

#define REPLACE_BOSS_TRACK(bgmID, areaID)                                       \
    case bgmID:                                                                 \
        if (!configHandler->getBossTrack(areaID)->getPlayOriginal()) {          \
            if (!g_hooks->getConfigHandler()->getStartTrack()) {                \
                g_hooks->getConfigHandler()->setStartTrack(true);               \
                g_hooks->getConfigHandler()->setTrackID(areaID);                \
                g_hooks->getConfigHandler()->setTrackType(                      \
                    ConfigHandler::TrackType::TRACK_BOSS);                      \
            }                                                                   \
        }                                                                       \
        break;

HookAction onBgmStartPre(ModContext*, void* args, void*, void*) {
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    u32 bgmID = mods::arg<u32>(args, 1);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();
    bool playOriginal = true;

    // I need a better way to check for day to night
    // (and vice versa) track transitions
    switch (bgmID) {
        AREA_BGM_START_MAP(REPLACE_AREA_TRACK)
        DUNGEON_BGM_START_MAP(REPLACE_DUNGEON_TRACK)
        BOSS_BGM_START_MAP(REPLACE_BOSS_TRACK)
        // case Z2BGM_HIDDEN_VILLAGE:
        //     playOriginal = configHandler->getGeneralAreaPlayOriginal(GA_HIDDEN_VILLAGE);
        //     if (!playOriginal) {
        //         // Play custom Hidden Village
        //     }
        //     break;
        // Kakariko Graveyard would likely be better handled in sceneBgmStart()
    }

    g_isCustomMusicPlaying = !playOriginal;

    // Need to continue original hook, but immediately mute volume
    return HOOK_CONTINUE;
}

void onBgmStartPost(ModContext*, void*, void*, void*) {
    if (g_isCustomMusicPlaying) {
        // Mute original audio
    }
}

HookAction onBgmStop(ModContext*, void*, void*, void*) {
    g_hooks->setCustomMusicPlaying(false);
    return HOOK_CONTINUE;
}

HookAction onSubBgmStart(ModContext*, void* args, void*, void*) {
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    u32 bgmID = mods::arg<u32>(args, 1);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();

    if (bgmID == -1) {
        return HOOK_CONTINUE;
    }

    bool playOriginal = true;
    switch (bgmID) {
        BOSS_SUB_BMG_START_MAP(REPLACE_BOSS_TRACK)
    }

    return HOOK_CONTINUE;
}

HookAction onBgmStreamPlay(ModContext*, void* args, void*, void*) {
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();
    bool playOriginal = true;

    switch (seqMgr.getStreamBgmID()) {
        BOSS_BGM_STREAM_MAP(REPLACE_BOSS_TRACK)
    }

    return HOOK_CONTINUE;
}

HookAction onChangeBgmStatus(ModContext*, void* args, void*, void*) {
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    s32 status = mods::arg<s32>(args, 1);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();
    bool playOriginal = true;

    switch (seqMgr.getMainBgmID()) {
        case Z2BGM_BOSSBABA_2:  // Diababa
            switch (status) {
                case 1: // Diababa Vuln / Ook Appears --> Diababa Phase 2
                    // Play phase 2 music
                    break;

                case 2: // Diababa Phase 2 --> Diababa Vuln
                    // Play Diababa vulnerable music
                    break;
            }
            break;

        case Z2BGM_BOSSFIREMAN_0:   // Fyrus
            switch (status) {
                case 1: // Fyrus Phase 1 --> Fyrus Vuln
                    // Play Fyrus vulnerable music
                    break;

                case 2: // Fyrus Vuln --> Fyrus Phase 1
                    // Play Fyrus phase 1 music
                    break;
            }
            break;

        case Z2BGM_BOSS_OCTAEEL_1:  // Morpheel
            switch (status) {
                case 1: // Morpheel Vuln --> Morpheel Phase 2
                    // Play Morpheel phase 2 music
                    break;

                case 2: // Morpheel Phase 2 --> Morpheel Vuln
                    // Play Morpheel vulnerable music
                    break;
            }
            break;
    }
}

ModResult HooksManager::initialize(ModError* error) {
    g_hooks = this;
    ModResult result;
    PRE_HOOK(BgmStart, onBgmStartPre, "Failed to pre-hook bgmStart");
    POST_HOOK(BgmStart, onBgmStartPost, "Failed to post-hook bgmStart");
    PRE_HOOK(BgmStop, onBgmStop, "Failed to hook bgmStop");
    PRE_HOOK(SubBgmStart, onSubBgmStart, "Failed to hook subBgmStart");
    PRE_HOOK(BgmStreamPlay, onBgmStreamPlay, "Failed to hook bgmStreamPlay");
    PRE_HOOK(ChangeBgmStatus, onChangeBgmStatus, "Failed to hook changeBgmStatus");
    return result;
}