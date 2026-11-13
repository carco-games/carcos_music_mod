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
// #include "d/d_com_inf_game.h"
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
// DEFINE_HOOK(&Z2SceneMgr::setSceneName, SetSceneName);
// DEFINE_HOOK_SYMBOL("duskExecute", void(), DuskExecute);

#define REPLACE_TRACK_PRIMARY(bgmID, areaID, type)                          \
    case bgmID:                                                             \
        if (!configHandler->get##type##Track(areaID)->getPlayOriginal()) {  \
            if (!g_hooks->getAudioHandler()->getStartPrimaryTrack()) {      \
                g_hooks->getAudioHandler()->setStartPrimaryTrack(true);     \
                g_hooks->getAudioHandler()->setPrimaryTrackID(areaID);      \
                g_hooks->getAudioHandler()->setPrimaryTrackType(            \
                    TrackType::TRACK_##type);                               \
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
                    TrackType::TRACK_##type);                               \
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
                    TrackType::TRACK_##type);                               \
            }                                                               \
        }                                                                   \
        break;

// bool g_beginCustomSceneMusic = false;

// static const char* sSpotName[] = {
//     "F_SP00",  "F_SP103", "R_SP01",  "F_SP104", "R_SP107", "F_SP108", "R_SP108", "F_SP117",
//     "F_SP109", "R_SP109", "R_SP209", "F_SP110", "R_SP110", "F_SP111", "F_SP128", "R_SP128",
//     "F_SP115", "F_SP112", "F_SP126", "F_SP127", "R_SP127", "F_SP113", "F_SP116", "R_SP116",
//     "R_SP160", "R_SP161", "F_SP114", "F_SP118", "F_SP124", "F_SP125", "F_SP121", "F_SP122",
//     "F_SP123", "F_SP200", "F_SP102", "",        "R_SP300", "R_SP301", "T_ENEMY", "D_MN54",
//     "D_MN05",  "D_MN05B", "D_MN05A", "D_MN04",  "D_MN04B", "D_MN04A", "D_MN01",  "D_MN01B",
//     "D_MN01A", "D_MN10",  "D_MN10B", "D_MN10A", "D_MN11",  "D_MN11B", "D_MN11A", "D_MN06",
//     "D_MN06B", "D_MN06A", "D_MN07",  "D_MN07B", "D_MN07A", "D_MN08",  "D_MN08B", "D_MN08C",
//     "D_MN08A", "D_MN08D", "D_MN09",  "D_MN09A", "D_MN09B", "D_MN09C", "D_SB00",  "D_SB01",
//     "D_SB02",  "D_SB03",  "D_SB04",  "D_SB05",  "D_SB06",  "D_SB07",  "D_SB08",  "D_SB09",
//     "D_SB10",
// };

// void onSetSceneNamePost(ModContext*, void* args, void*, void*) {
//     Z2SceneMgr& sceneMgr = mods::arg_ref<Z2SceneMgr>(args, 0);
//     char* spot = mods::arg<char*>(args, 1);
//     s32 room = mods::arg<s32>(args, 2);
//     s32 layer = mods::arg<s32>(args, 3);

//     int spotNo = 0;
//     if (spot != NULL) {
//         for (spotNo = 0; spotNo < ARRAY_SIZE(sSpotName); spotNo++) {
//             if (strcmp(spot, sSpotName[spotNo]) == 0) {
//                 break;
//             }
//         }

//         if (spotNo == ARRAY_SIZE(sSpotName)) {
//             spotNo = Z2SCENE_NONE;
//         }
//     }

//     switch (spotNo) {
//         case Z2SCENE_ORDON_VILLAGE:
//             if (room == 0) {
//                 switch (layer) {
//                     case 1:
//                     case 8:
//                     case 10:
//                     case 11:
//                         break;

//                     default:
//                         g_beginCustomSceneMusic = true;
//                         break;
//                 }
//             } else if (room == 1) {
//                 switch (layer) {
//                     case 1:
//                     case 12:
//                     case 5:
//                     case 8:
//                     case 9:
//                         break;

//                     case 3:
//                         if (!dComIfGs_isSaveSwitch(0xa)) {
//                             break;
//                         }
//                     case 4:
//                         if (dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[18])
//                                 /* dSv_event_flag_c::F_0625 - Faron Woods - Saved Talo and a monkey */
//                             && !dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[625]))
//                         {
//                             break;
//                         }
//                     default:
//                         g_beginCustomSceneMusic = true;
//                         break;

//                 }
//             }
//     }
// }

HookAction onBgmStartPre(ModContext*, void* args, void*, void*) {
    mods::log::debug("Starting bgm");
    // Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    u32 bgmID = mods::arg<u32>(args, 1);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();

    Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);

    // I need a better way to check for day to night
    // (and vice versa) track transitions
    switch (bgmID) {
        // General Areas
        case Z2BGM_CASTLE_TOWN:
            g_hooks->getAudioHandler()->loadTrack(GA_CASTLE_TOWN, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_RANCH:
            g_hooks->getAudioHandler()->loadTrack(GA_ORDON_RANCH, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_SUB_DUNGEON:
            g_hooks->getAudioHandler()->loadTrack(GA_CAVE, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_DEATH_MOUNTAIN01:
            g_hooks->getAudioHandler()->loadTrack(GA_DEATH_MOUNTAIN, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_FILONE_FOREST:
            g_hooks->getAudioHandler()->loadTrack(GA_FARON_WOODS, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_DESERT:
            g_hooks->getAudioHandler()->loadTrack(GA_GERUDO_DESERT, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_FIELD_LINK_DAY:
            g_hooks->getAudioHandler()->loadTrack(GA_HYRULE_FIELD_DAY, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_FIELD_LINK_NIGHT:
            g_hooks->getAudioHandler()->loadTrack(GA_HYRULE_FIELD_NIGHT, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_INDOOR:
            g_hooks->getAudioHandler()->loadTrack(GA_INSIDE_A_HOUSE, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_DEATH_MOUNTAIN02:
            g_hooks->getAudioHandler()->loadTrack(GA_INSIDE_DEATH_MOUNTAIN, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_KAKARIKO:
            g_hooks->getAudioHandler()->loadTrack(GA_KAKARIKO_VILLAGE, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_CHURCH2:
            g_hooks->getAudioHandler()->loadTrack(GA_KAKARIKO_SANCTUARY, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_LAKE:
            g_hooks->getAudioHandler()->loadTrack(GA_LAKE_HYLIA, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_HOLY_FOREST:
            g_hooks->getAudioHandler()->loadTrack(GA_LOST_WOODS, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_SHOP_MARO:
            g_hooks->getAudioHandler()->loadTrack(GA_MALO_MART, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_TOAL_VILLEGE:
            // if (g_beginCustomSceneMusic) {
            g_hooks->getAudioHandler()->loadTrack(GA_ORDON_VILLAGE, TrackType::TRACK_GeneralArea);
                // g_beginCustomSceneMusic = false;
            // }
            break;

        case Z2BGM_TWILIGHT:
            g_hooks->getAudioHandler()->loadTrack(GA_TWILIGHT, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_SHOP01:
            g_hooks->getAudioHandler()->loadTrack(GA_SHOP, TrackType::TRACK_GeneralArea);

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

// void onBgmStartPre(ModContext*, void* args, void*, void*) {
//     // If audio service doesn't already, immediately mute original music
//     mods::log::debug("Started bgm");
// }

void onProcessBgmFramework(ModContext*, void* args, void*, void*) {
    if (g_hooks->getAudioHandler()->checkDuck()) {
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(0.0f, 0);
    } else {
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);
    }
}

HookAction onBgmStop(ModContext*, void* args, void*, void*) {
    // g_hooks->getAudioHandler()->setStopPrimaryTrack(true);
    g_hooks->getAudioHandler()->stopBgmMusic();
    return HOOK_CONTINUE;
}

HookAction onSubBgmStart(ModContext*, void* args, void*, void*) {
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    u32 bgmID = mods::arg<u32>(args, 1);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();

    if (bgmID == -1) {
        return HOOK_CONTINUE;
    }

    // switch (bgmID) {
    //     case Z2BGM_BOSSBABA_0:

        // REPLACE_TRACK_SECONDARY(Z2BGM_BOSSBABA_0, BOSS_DIABABA_INTRO, Boss);
        // REPLACE_TRACK_SECONDARY(Z2BGM_BOSSFIREMAN_1, BOSS_FYRUS_INTRO, Boss);
        // REPLACE_TRACK_SECONDARY(Z2BGM_BOSS_OCTAEEL_D01, BOSS_MORPHEEL_INTRO_1, Boss);
        // REPLACE_TRACK_SECONDARY(Z2BGM_BOSS_OCTAEEL_D02, BOSS_MORPHEEL_INTRO_2, Boss);
        // REPLACE_TRACK_SECONDARY(Z2BGM_DRAGON_D01, BOSS_ARGOROK_INTRO_1, Boss);
        // REPLACE_TRACK_SECONDARY(Z2BGM_DRAGON_D02, BOSS_ARGOROK_INTRO_2, Boss);
        // REPLACE_TRACK_SECONDARY(Z2BGM_GOMA_D01, BOSS_ARMOGOHMA_INTRO, Boss);
        // REPLACE_TRACK_SECONDARY(Z2BGM_HARAGIGANT_D01, BOSS_STALLORD_INTRO_1, Boss);
        // REPLACE_TRACK_SECONDARY(Z2BGM_HARAGIGANT_D02, BOSS_STALLORD_INTRO_2, Boss);
        // REPLACE_TRACK_SECONDARY(Z2BGM_BOSS_SNOWWOMAN_D1, BOSS_BLIZZETA_INTRO, Boss);
    // }

    return HOOK_CONTINUE;
}

HookAction onSubBgmStop(ModContext*, void* args, void*, void*) {
    return HOOK_CONTINUE;
}

HookAction onBgmStreamPlay(ModContext*, void* args, void*, void*) {
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    ConfigHandler* configHandler = g_hooks->getConfigHandler();

    // switch (seqMgr.getStreamBgmID()) {
        // REPLACE_TRACK_AST(0x2000016, BOSS_DIABABA_END, Boss);
        // REPLACE_TRACK_AST(0x200001E, BOSS_FYRUS_END, Boss);
        // REPLACE_TRACK_AST(0x2000020, BOSS_MORPHEEL_END, Boss);
        // REPLACE_TRACK_AST(0x2000048, BOSS_STALLORD_END, Boss);
        // REPLACE_TRACK_AST(0x2000049, BOSS_ARGOROK_END, Boss);
        // REPLACE_TRACK_AST(0x200004F, BOSS_ARMOGOHMA_END, Boss);
    // }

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
    PRE_HOOK(BgmStart, onBgmStartPre, "Failed to post-hook bgmStart");
    PRE_HOOK(BgmStop, onBgmStop, "Failed to hook bgmStop");
    PRE_HOOK(SubBgmStart, onSubBgmStart, "Failed to hook subBgmStart");
    PRE_HOOK(BgmStreamPlay, onBgmStreamPlay, "Failed to hook bgmStreamPlay");
    PRE_HOOK(ChangeBgmStatus, onChangeBgmStatus, "Failed to hook changeBgmStatus");
    // PRE_HOOK(SceneBgmStart, onSceneBgmStart, "Failed to hook sceneBgmStart");
    POST_HOOK(ProcessBgmFramework, onProcessBgmFramework, "Failed to hook processBgmFramework");
    // POST_HOOK(SetSceneName, onSetSceneNamePost, "Failed to hook setSceneName");
    return result;
}