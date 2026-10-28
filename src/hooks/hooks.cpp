#include "hooks.hpp"
#include "../config/config.hpp"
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

DEFINE_HOOK(&Z2SeqMgr::bgmStart, BgmStart);
DEFINE_HOOK(&Z2SeqMgr::bgmStop, BgmStop);
DEFINE_HOOK(&Z2SeqMgr::subBgmStart, SubBgmStart);
DEFINE_HOOK(&Z2SeqMgr::bgmStreamPlay, BgmStreamPlay);
DEFINE_HOOK(&Z2SeqMgr::changeBgmStatus, ChangeBgmStatus);
DEFINE_HOOK(&Z2SceneMgr::sceneBgmStart, SceneBgmStart);
DEFINE_HOOK(&Z2SeqMgr::processBgmFramework, ProcessBgmFramework);
// DEFINE_HOOK_SYMBOL("duskExecute", void(), DuskExecute);

#define REPLACE_TRACK_PRIMARY(bgmID, areaID, type)                                  \
    case bgmID:                                                             \
        if (!configHandler->get##type##Track(areaID)->getPlayOriginal()) {  \
            if (!g_hooks->getAudioHandler()->getStartPrimaryTrack()) {      \
                g_hooks->getAudioHandler()->setStartPrimaryTrack(true);     \
                g_hooks->getAudioHandler()->setPrimaryTrackID(areaID);      \
                g_hooks->getAudioHandler()->setPrimaryTrackType(            \
                    AudioHandler::TrackType::TRACK_##type);                 \
            }                                                               \
        }                                                                   \
        break;

#define REPLACE_TRACK_SECONDARY(bgmID, areaID, type)                        \
    case bgmID:                                                             \
        if (!configHandler->get##type##Track(areaID)->getPlayOriginal()) {  \
            if (!g_hooks->getAudioHandler()->getStartSecondaryTrack()) {    \
                g_hooks->getAudioHandler()->setStartSecondaryTrack(true);   \
                g_hooks->getAudioHandler()->setSecondaryTrackID(areaID);    \
                g_hooks->getAudioHandler()->setSecondaryTrackType(          \
                    AudioHandler::TrackType::TRACK_##type);                 \
            }                                                               \
        }                                                                   \
        break;

#define REPLACE_TRACK_AST(bgmID, areaID, type)                              \
    case bgmID:                                                             \
        if (!configHandler->get##type##Track(areaID)->getPlayOriginal()) {  \
            if (!g_hooks->getAudioHandler()->getStartAstTrack()) {          \
                g_hooks->getAudioHandler()->setStartAstTrack(true);         \
                g_hooks->getAudioHandler()->setAstTrackID(areaID);          \
                g_hooks->getAudioHandler()->setAstTrackType(                \
                    AudioHandler::TrackType::TRACK_##type);                 \
            }                                                               \
        }                                                                   \
        break;


bool g_bypassBgmStop = false;

// HookAction onBgmStartPre(ModContext*, void* args, void*, void*) {
//     Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);
//     return HOOK_CONTINUE;
// }

HookAction onBgmStartPost(ModContext*, void* args, void*, void*) {
    mods::log::debug("Starting bgm");
    // Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    u32 bgmID = mods::arg<u32>(args, 1);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();

    Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);

    // I need a better way to check for day to night
    // (and vice versa) track transitions
    switch (bgmID) {
        case Z2BGM_CASTLE_TOWN:
            if (!configHandler->getGeneralAreaTrack(GA_CASTLE_TOWN)->getPlayOriginal()) {
                if (!g_hooks->getAudioHandler()->getStartPrimaryTrack()) {
                    const std::string filePath = g_hooks->getConfigHandler()->getGeneralAreaFilepath(GA_CASTLE_TOWN);
                    g_hooks->getAudioHandler()->loadPrimaryTrack(filePath, GA_CASTLE_TOWN, AudioHandler::TrackType::TRACK_GeneralArea);
                    g_hooks->getAudioHandler()->initializePrimaryPlayback();
                }
            }
            break;

        case Z2BGM_RANCH:
            mods::log::debug("Handling Ordon Ranch");
            if (!configHandler->getGeneralAreaTrack(GA_ORDON_RANCH)->getPlayOriginal()) {
                // Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(0.0f, 0);
                // if (!g_hooks->getAudioHandler()->getStartPrimaryTrack()) {
                    mods::log::debug("Starting Ordon Ranch Custom Track");
                    // g_hooks->getAudioHandler()->setStartPrimaryTrack(true);
                    const std::string filePath = g_hooks->getConfigHandler()->getGeneralAreaFilepath(GA_ORDON_RANCH);
                    g_hooks->getAudioHandler()->loadPrimaryTrack(filePath, GA_ORDON_RANCH, AudioHandler::TrackType::TRACK_GeneralArea);
                    g_hooks->getAudioHandler()->initializePrimaryPlayback();
                    
                // }
            }
            break;
        // General Areas
        // REPLACE_TRACK_PRIMARY(Z2BGM_SUB_DUNGEON, GA_CAVE, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DEATH_MOUNTAIN01, GA_DEATH_MOUNTAIN, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_FILONE_FOREST, GA_FARON_WOODS, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DESERT, GA_GERUDO_DESERT, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_FIELD_LINK_DAY, GA_HYRULE_FIELD_DAY, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_FIELD_LINK_NIGHT, GA_HYRULE_FIELD_NIGHT, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_INDOOR, GA_INSIDE_A_HOUSE, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DEATH_MOUNTAIN02, GA_INSIDE_DEATH_MOUNTAIN, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_KAKARIKO, GA_KAKARIKO_VILLAGE, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_CHURCH2, GA_KAKARIKO_SANCTUARY, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_LAKE, GA_LAKE_HYLIA, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_HOLY_FOREST, GA_LOST_WOODS, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_SHOP_MARO, GA_MALO_MART, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_TOAL_VILLEGE, GA_ORDON_VILLAGE, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_TWILIGHT, GA_TWILIGHT, GeneralArea);
        // REPLACE_TRACK_PRIMARY(Z2BGM_SHOP01, GA_SHOP, GeneralArea);

        // // Dungeons
        // REPLACE_TRACK_PRIMARY(Z2BGM_DUNGEON_FOREST, DUNG_FOREST_TEMPLE, Dungeon);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DUNGEON_LV2, DUNG_GORON_MINES, Dungeon);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DUNGEON_LV3, DUNG_LAKEBED_TEMPLE, Dungeon);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DUNGEON_LV4, DUNG_ARBITERS_GROUNDS, Dungeon);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DUNGEON_LV5, DUNG_SNOWPEAK_RUINS, Dungeon);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DUNGEON_LV6, DUNG_TEMPLE_OF_TIME, Dungeon);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DUNGEON_LV7, DUNG_CITY_IN_THE_SKY, Dungeon);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DUNGEON_LV8, DUNG_PALACE_OF_TWILIGHT, Dungeon);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DUNGEON_LV9_02, DUNG_HYRULE_CASTLE, Dungeon);

        // // Bosses
        // REPLACE_TRACK_PRIMARY(Z2BGM_BOSSBABA_1, BOSS_DIABABA_PHASE_1, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_BOSSBABA_2, BOSS_DIABABA_PHASE_2, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_BOSSFIREMAN_0, BOSS_FYRUS_PHASE_1, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_BOSS_OCTAEEL_0, BOSS_MORPHEEL_PHASE_1, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_BOSS_OCTAEEL_1, BOSS_MORPHEEL_PHASE_2, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DRAGON_BTL01, BOSS_ARGOROK_PHASE_1, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_DRAGON_BTL02, BOSS_ARGOROK_PHASE_2, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_GOMA_BTL01, BOSS_ARMOGOHMA_PHASE_1, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_GOMA_BTL02, BOSS_ARMOGOHMA_PHASE_2, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_HARAGIGANT_BTL01, BOSS_STALLORD_PHASE_1, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_HARAGIGANT_BTL02, BOSS_STALLORD_PHASE_2, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_BOSS_SNOWWOMAN_0, BOSS_BLIZZETA_PHASE_1, Boss);
        // REPLACE_TRACK_PRIMARY(Z2BGM_BOSS_SNOWWOMAN_1, BOSS_BLIZZETA_PHASE_2, Boss);
        // case Z2BGM_HIDDEN_VILLAGE:
        //     playOriginal = configHandler->getGeneralAreaPlayOriginal(GA_HIDDEN_VILLAGE);
        //     if (!playOriginal) {
        //         // Play custom Hidden Village
        //     }
        //     break;
        // Kakariko Graveyard would likely be better handled in sceneBgmStart()
    }

    // Need to continue original hook, but immediately mute volume
    // mods::log::debug("About to continue original function");
    return HOOK_CONTINUE;
}

// void onBgmStartPost(ModContext*, void* args, void*, void*) {
//     // If audio service doesn't already, immediately mute original music
//     mods::log::debug("Started bgm");
// }

void onProcessBgmFramework(ModContext*, void* args, void*, void*) {
    if (g_hooks->getAudioHandler()->getPrimaryTrackPlaying()) {
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(0.0f, 0);
    }
}

HookAction onBgmStop(ModContext*, void* args, void*, void*) {
    // g_hooks->getAudioHandler()->setStopPrimaryTrack(true);
    if (g_hooks->getAudioHandler()->getAllowFadeOut()) {
        g_hooks->getAudioHandler()->fadeOutPrimary(1000, 0.0f);
    }
    return HOOK_CONTINUE;
}

HookAction onSubBgmStart(ModContext*, void* args, void*, void*) {
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    u32 bgmID = mods::arg<u32>(args, 1);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();

    if (bgmID == -1) {
        return HOOK_CONTINUE;
    }

    switch (bgmID) {
        REPLACE_TRACK_SECONDARY(Z2BGM_BOSSBABA_0, BOSS_DIABABA_INTRO, Boss);
        REPLACE_TRACK_SECONDARY(Z2BGM_BOSSFIREMAN_1, BOSS_FYRUS_INTRO, Boss);
        REPLACE_TRACK_SECONDARY(Z2BGM_BOSS_OCTAEEL_D01, BOSS_MORPHEEL_INTRO_1, Boss);
        REPLACE_TRACK_SECONDARY(Z2BGM_BOSS_OCTAEEL_D02, BOSS_MORPHEEL_INTRO_2, Boss);
        REPLACE_TRACK_SECONDARY(Z2BGM_DRAGON_D01, BOSS_ARGOROK_INTRO_1, Boss);
        REPLACE_TRACK_SECONDARY(Z2BGM_DRAGON_D02, BOSS_ARGOROK_INTRO_2, Boss);
        REPLACE_TRACK_SECONDARY(Z2BGM_GOMA_D01, BOSS_ARMOGOHMA_INTRO, Boss);
        REPLACE_TRACK_SECONDARY(Z2BGM_HARAGIGANT_D01, BOSS_STALLORD_INTRO_1, Boss);
        REPLACE_TRACK_SECONDARY(Z2BGM_HARAGIGANT_D02, BOSS_STALLORD_INTRO_2, Boss);
        REPLACE_TRACK_SECONDARY(Z2BGM_BOSS_SNOWWOMAN_D1, BOSS_BLIZZETA_INTRO, Boss);
    }

    return HOOK_CONTINUE;
}

HookAction onSubBgmStop(ModContext*, void* args, void*, void*) {
    return HOOK_CONTINUE;
}

HookAction onBgmStreamPlay(ModContext*, void* args, void*, void*) {
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();

    switch (seqMgr.getStreamBgmID()) {
        REPLACE_TRACK_AST(0x2000016, BOSS_DIABABA_END, Boss);
        REPLACE_TRACK_AST(0x200001E, BOSS_FYRUS_END, Boss);
        REPLACE_TRACK_AST(0x2000020, BOSS_MORPHEEL_END, Boss);
        REPLACE_TRACK_AST(0x2000048, BOSS_STALLORD_END, Boss);
        REPLACE_TRACK_AST(0x2000049, BOSS_ARGOROK_END, Boss);
        REPLACE_TRACK_AST(0x200004F, BOSS_ARMOGOHMA_END, Boss);
    }

    return HOOK_CONTINUE;
}

HookAction onChangeBgmStatus(ModContext*, void* args, void*, void*) {
    Z2SeqMgr* seqMgr = mods::arg<Z2SeqMgr*>(args, 0);
    s32 status = mods::arg<s32>(args, 1);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();

    if (seqMgr) {
        switch (seqMgr->getMainBgmID()) {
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

    return HOOK_CONTINUE;
}

HookAction onSceneBgmStart(ModContext*, void* args, void*, void*) {
    mods::log::debug("Starting scene bgm");
    return HOOK_CONTINUE;
}

ModResult HooksManager::initialize(ConfigHandler* config_handler, AudioHandler* audio_handler, ModError* error) {
    configHandler = config_handler;
    audioHandler = audio_handler;
    g_hooks = this;
    ModResult result;
    // PRE_HOOK(BgmStart, onBgmStartPre, "Failed to pre-hook bgmStart");
    PRE_HOOK(BgmStart, onBgmStartPost, "Failed to post-hook bgmStart");
    PRE_HOOK(BgmStop, onBgmStop, "Failed to hook bgmStop");
    PRE_HOOK(SubBgmStart, onSubBgmStart, "Failed to hook subBgmStart");
    PRE_HOOK(BgmStreamPlay, onBgmStreamPlay, "Failed to hook bgmStreamPlay");
    PRE_HOOK(ChangeBgmStatus, onChangeBgmStatus, "Failed to hook changeBgmStatus");
    // PRE_HOOK(SceneBgmStart, onSceneBgmStart, "Failed to hook sceneBgmStart");
    POST_HOOK(ProcessBgmFramework, onProcessBgmFramework, "Failed to hook processBgmFramework");
    return result;
}