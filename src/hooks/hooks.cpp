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

void playTrack(int64_t trackID, int64_t trackType) {
    g_hooks->getAudioHandler()->loadTrack(trackID, trackType);
}

HookAction onBgmStartPre(ModContext*, void* args, void*, void*) {
    // If music player is active, skip track replacement logic
    if (g_hooks->getAudioHandler()->getMusicPlayerStream()->isPlaying()) {
        return HOOK_CONTINUE;
    }

    mods::log::debug("Starting bgm");
    u32 bgmID = mods::arg<u32>(args, 1);

    Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);

    // I need a better way to check for day to night
    // (and vice versa) track transitions
    switch (bgmID) {
        // General Areas
        case Z2BGM_CASTLE_TOWN:
            playTrack(GA_CASTLE_TOWN, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_RANCH:
            playTrack(GA_ORDON_RANCH, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_SUB_DUNGEON:
            playTrack(GA_CAVE, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_DEATH_MOUNTAIN01:
            playTrack(GA_DEATH_MOUNTAIN, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_FILONE_FOREST:
            playTrack(GA_FARON_WOODS, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_DESERT:
            playTrack(GA_GERUDO_DESERT, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_FIELD_LINK_DAY:
            playTrack(GA_HYRULE_FIELD_DAY, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_FIELD_LINK_NIGHT:
            playTrack(GA_HYRULE_FIELD_NIGHT, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_INDOOR:
            playTrack(GA_INSIDE_A_HOUSE, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_DEATH_MOUNTAIN02:
            playTrack(GA_INSIDE_DEATH_MOUNTAIN, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_KAKARIKO:
            playTrack(GA_KAKARIKO_VILLAGE, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_CHURCH2:
            playTrack(GA_KAKARIKO_SANCTUARY, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_LAKE:
            playTrack(GA_LAKE_HYLIA, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_HOLY_FOREST:
            playTrack(GA_LOST_WOODS, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_SHOP_MARO:
            playTrack(GA_MALO_MART, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_TOAL_VILLEGE:
            playTrack(GA_ORDON_VILLAGE, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_TWILIGHT:
            playTrack(GA_TWILIGHT, TrackType::TRACK_GeneralArea);
            break;

        case Z2BGM_SHOP01:
            playTrack(GA_SHOP, TrackType::TRACK_GeneralArea);
            break;

        // Dungeons
        case Z2BGM_DUNGEON_FOREST:
            playTrack(DUNG_FOREST_TEMPLE, TrackType::TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV2:
            playTrack(DUNG_GORON_MINES, TrackType::TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV3:
            playTrack(DUNG_LAKEBED_TEMPLE, TrackType::TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV4:
            playTrack(DUNG_ARBITERS_GROUNDS, TrackType::TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV5:
            playTrack(DUNG_SNOWPEAK_RUINS, TrackType::TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV6:
            playTrack(DUNG_TEMPLE_OF_TIME, TrackType::TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV7:
            playTrack(DUNG_CITY_IN_THE_SKY, TrackType::TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV8:
            playTrack(DUNG_PALACE_OF_TWILIGHT, TrackType::TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV9_02:
            playTrack(DUNG_HYRULE_CASTLE, TrackType::TRACK_Dungeon);
            break;

        // Bosses
        case Z2BGM_BOSSBABA_1:
            playTrack(BOSS_DIABABA_PHASE_1, TrackType::TRACK_Boss);
            break;

        case Z2BGM_BOSSBABA_2:
            playTrack(BOSS_DIABABA_PHASE_2, TrackType::TRACK_Boss);
            break;
        
        case Z2BGM_BOSSFIREMAN_0:
            playTrack(BOSS_FYRUS_PHASE_1, TrackType::TRACK_Boss);
            break;

        case Z2BGM_BOSS_OCTAEEL_0:
            playTrack(BOSS_MORPHEEL_PHASE_1, TrackType::TRACK_Boss);
            break;

        case Z2BGM_BOSS_OCTAEEL_1:
            playTrack(BOSS_MORPHEEL_PHASE_2, TrackType::TRACK_Boss);
            break;

        case Z2BGM_DRAGON_BTL01:
            playTrack(BOSS_ARGOROK_PHASE_1, TrackType::TRACK_Boss);
            break;

        case Z2BGM_DRAGON_BTL02:
            playTrack(BOSS_ARGOROK_PHASE_2, TrackType::TRACK_Boss);
            break;

        case Z2BGM_GOMA_BTL01:
            playTrack(BOSS_ARMOGOHMA_PHASE_1, TrackType::TRACK_Boss);
            break;

        case Z2BGM_GOMA_BTL02:
            playTrack(BOSS_ARMOGOHMA_PHASE_2, TrackType::TRACK_Boss);
            break;

        case Z2BGM_HARAGIGANT_BTL01:
            playTrack(BOSS_STALLORD_PHASE_1, TrackType::TRACK_Boss);
            break;

        case Z2BGM_HARAGIGANT_BTL02:
            playTrack(BOSS_STALLORD_PHASE_2, TrackType::TRACK_Boss);
            break;

        case Z2BGM_BOSS_SNOWWOMAN_0:
            playTrack(BOSS_BLIZZETA_PHASE_1, TrackType::TRACK_Boss);
            break;

        case Z2BGM_BOSS_SNOWWOMAN_1:
            playTrack(BOSS_BLIZZETA_PHASE_2, TrackType::TRACK_Boss);
            break;

        // case Z2BGM_HIDDEN_VILLAGE:
        //     playOriginal = configHandler->getGeneralAreaPlayOriginal(GA_HIDDEN_VILLAGE);
        //     if (!playOriginal) {
        //         // Play custom Hidden Village
        //     }
        //     break;
        // Kakariko Graveyard
    }

    return HOOK_CONTINUE;
}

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
    u32 bgmID = mods::arg<u32>(args, 1);

    if (bgmID == -1) {
        return HOOK_CONTINUE;
    }

    switch (bgmID) {
        case Z2BGM_BOSSBABA_0:
            playTrack(BOSS_DIABABA_INTRO, TrackType::TRACK_Boss);
            break;

        case Z2BGM_BOSSFIREMAN_1:
            playTrack(BOSS_FYRUS_INTRO, TrackType::TRACK_Boss);
            break;

        case Z2BGM_BOSS_OCTAEEL_D01:
            playTrack(BOSS_MORPHEEL_INTRO_1, TrackType::TRACK_Boss);
            break;

        case Z2BGM_BOSS_OCTAEEL_D02:
            playTrack(BOSS_MORPHEEL_INTRO_2, TrackType::TRACK_Boss);
            break;

        case Z2BGM_DRAGON_D01:
            playTrack(BOSS_ARGOROK_INTRO_1, TrackType::TRACK_Boss);
            break;
            
        case Z2BGM_DRAGON_D02:
            playTrack(BOSS_ARGOROK_INTRO_2, TrackType::TRACK_Boss);
            break;

        case Z2BGM_GOMA_D01:
            playTrack(BOSS_ARMOGOHMA_INTRO, TrackType::TRACK_Boss);
            break;

        case Z2BGM_HARAGIGANT_D01:
            playTrack(BOSS_STALLORD_INTRO_1, TrackType::TRACK_Boss);
            break;

        case Z2BGM_HARAGIGANT_D02:
            playTrack(BOSS_STALLORD_INTRO_2, TrackType::TRACK_Boss);
            break;

        case Z2BGM_BOSS_SNOWWOMAN_D1:
            playTrack(BOSS_BLIZZETA_INTRO, TrackType::TRACK_Boss);
            break;
    }

    return HOOK_CONTINUE;
}

HookAction onSubBgmStop(ModContext*, void* args, void*, void*) {
    return HOOK_CONTINUE;
}

HookAction onBgmStreamPlay(ModContext*, void* args, void*, void*) {
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);

    switch (seqMgr.getStreamBgmID()) {
        case 0x02000003: // ???
            break;

        case 0x2000000: // File select music
            // playTrack(MISC_FILE_SELECT, TrackType::TRACK_Misc);
            break;

        case 0x200000A: // ???
            break;

        case 0x200000D:
            // playTrack(BOSS_OOK_INTRO, TrackType::TRACK_Boss);
            break;

        case 0x200000E:
            // playTrack(BOSS_OOK_END, TrackType::TRACK_Boss);
            break;

        case 0x200000F:
            // playTrack(DEMO_PRE_BRIDGE_OF_ELDIN_FIGHT, TrackType::TRACK_Cutscene);
            break;

        case 0x2000010:
            // playTrack(DEMO_POST_BRIDGE_OF_ELDIN_FIGHT, TrackType::TRACK_Cutscene);
            break;

        case 0x2000016:
            playTrack(BOSS_DIABABA_END, TrackType::TRACK_Boss);
            break;

        case 0x200001E:
            playTrack(BOSS_FYRUS_END, TrackType::TRACK_Boss);
            break;

        case 0x2000020:
            playTrack(BOSS_MORPHEEL_END, TrackType::TRACK_Boss);
            break;

        case 0x2000023: // ???
            break;

        case 0x2000037: // ???
            break;

        case 0x2000038:
            // playTrack(MISC_CUTSCENE_GET_JINGLE, TrackType::TRACK_Misc);
            break;

        case 0x200003F:
            // playTrack(MISC_GREAT_FAIRY, TrackType::TRACK_Misc);
            break;

        case 0x2000041:
            // playTrack(MISC_PHANTOM_ZANT_INTRO_1, TrackType::TRACK_Misc);
            break;

        case 0x2000042:
            // playTrack(MISC_PHANTOM_ZANT_INTRO_2, TrackType::TRACK_Misc);
            break;

        case 0x2000048:
            playTrack(BOSS_STALLORD_END, TrackType::TRACK_Boss);
            break;

        case 0x2000049:
            playTrack(BOSS_ARGOROK_END, TrackType::TRACK_Boss);
            break;

        case 0x200004E:
            // playTrack(MISC_ARMOGOHMA_POST_PHASE_1, TrackType::TRACK_Misc);
            break;

        case 0x200004F:
            playTrack(BOSS_ARMOGOHMA_END, TrackType::TRACK_Boss);
            break;

        case 0x2000055: // ???
            break;

        case 0x2000059:
            playTrack(BOSS_BLIZZETA_END, TrackType::TRACK_Boss);
            break;

        case 0x200005A:
            // playTrack(MISC_YETO_YETA_EMBRACE, TrackType::TRACK_Misc);
            break;

        case 0x200005B:
            // playTrack(MISC_POST_YETO_YETA_EMBRACE, TrackType::TRACK_Misc);
            break;

        case 0x200005C: // ???
            break;
            
        case 0x200005D:
            playTrack(BOSS_GANONDORF_HORSEBACK_PHASE_1, TrackType::TRACK_Boss);
            break;

        case 0x200005E: // ???
            break;

        case 0x200005F: // ???
            break;

        case 0x2000062:
            // playTrack(DEMO_GANON_PHASE_1_INTRO, TrackType::TRACK_Cutscene);
            break;

        case 0x200007C: // ???
            break;
    }

    return HOOK_CONTINUE;
}

void changeBgmMusic(int64_t trackID, int64_t trackType) {
    
}

HookAction onChangeBgmStatus(ModContext*, void* args, void*, void*) {
    Z2SeqMgr* seqMgr = mods::arg<Z2SeqMgr*>(args, 0);
    s32 status = mods::arg<s32>(args, 1);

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