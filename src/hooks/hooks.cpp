#include "hooks.hpp"
#include "mods/hook.hpp"
#include "config.hpp"
#include "mods/svc/hook.hpp"
#include "mods/svc/log.hpp"
#include "Z2AudioLib/Z2SeqMgr.h"
#include "Z2AudioLib/Z2SceneMgr.h"
#include "Z2AudioLib/Z2SoundMgr.h"
#include "Z2AudioLib/Z2LinkMgr.h"
#include "Z2AudioLib/Z2StatusMgr.h"
#include "m_Do/m_Do_audio.h"
#include "Z2DxStreamMgr.hpp"
#include "../ui/music_player.hpp"
#include "JSystem/JAudio2/JAIStream.h"
#include "d/d_demo.h"
#include "d/actor/d_a_b_bq.h"

// confrontation - 33554447
// horse victory - 33554448
// in kakariko chasing after KB bgm id - 16777263
// carriage escort start bgm id - 16777220

IMPORT_SERVICE(HookService, svc_hook);

DEFINE_HOOK(&Z2SeqMgr::bgmStart, BgmStart);
DEFINE_HOOK(&Z2SeqMgr::bgmStop, BgmStop);
DEFINE_HOOK(&Z2SeqMgr::subBgmStart, SubBgmStart);
DEFINE_HOOK(&Z2SeqMgr::subBgmStop, SubBgmStop);
DEFINE_HOOK(&Z2SeqMgr::startBattleBgm, StartBattleBgm);
DEFINE_HOOK(&Z2SeqMgr::battleBgmFramework, BattleBgmFramework);
DEFINE_HOOK(&Z2SeqMgr::bgmStreamPlay, BgmStreamPlay);
DEFINE_HOOK(&Z2SeqMgr::changeBgmStatus, ChangeBgmStatus);
DEFINE_HOOK(&Z2SeqMgr::processBgmFramework, ProcessBgmFramework);
DEFINE_HOOK_SYMBOL("JAIStreamMgr::startSound", bool(JAIStreamMgr*, JAISoundID, JAISoundHandle*, const JGeometry::TVec3<f32>*, std::shared_ptr<dusk::mods::svc::audio_res::bst::StreamReplacementSlot>), StartSound);
DEFINE_HOOK_SYMBOL("JAIStream::JAISound_tryDie_", bool(JAIStream*), StreamStop);
DEFINE_HOOK(dDemo_c::update, DemoUpdate);
DEFINE_HOOK_SYMBOL("daB_BQ_Execute", void(b_bq_class*), DiababaDemoCamera);
DEFINE_HOOK_SYMBOL("JAIStream::JAIStreamMgr_mixOut_", void(JAIStream*, JASSoundParams&, JAISoundActivity), JAIStreamMgr_mixOut_);

bool streamPending{false};
int64_t streamPendingID{};
int64_t streamPendingDemoID{};

bool gameOverPending{false};

bool g_inPrelaunch{true};
bool g_introTrackPending{false};

void setDemoStreamPending(int64_t trackID, uint32_t demoID) {
    streamPending = true;
    streamPendingID = trackID;
    streamPendingDemoID = demoID;
    TrackConfig& trackConfig = Z2DxGetConfig().getTrackConfig(TRACK_Cutscene, trackID);
    Z2DxGetStreamMgr().setDuckDemoTrack(!trackConfig.getPlayOriginal().value());
    Z2DxGetStreamMgr().setPendingDemoID(demoID);
}

void playTrack(int64_t trackID, int64_t trackType, uint32_t demoID = 0, uint32_t originalID = -1) {
    Z2DxGetStreamMgr().loadTrack(trackID, trackType, demoID, originalID);
}

void playSubTrack(int64_t trackID, int64_t trackType, uint32_t demoID = 0) {
    Z2DxGetStreamMgr().loadTrack(trackID, trackType, demoID);
    Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(trackID, trackType);
    if (stream) {
        stream->setIsSubBgm(true);
    }
}

HookAction onMixOut(ModContext*, void* args, void*, void*) {
    JAIStream* stream = mods::arg<JAIStream*>(args, 0);

    if (streamPending && static_cast<int64_t>(stream->soundID_) == Z2DxGetStreamMgr().getPendingDemoID() && Z2DxGetStreamMgr().getDuckDemoTrack()) {
        mods::log::debug("Manually muting demo track");
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(0.0f, 0);
        Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(0.0f, 0);
    }

    if (streamPending && stream->status_.isPlaying() && static_cast<int64_t>(stream->soundID_) == streamPendingDemoID) {
        playTrack(streamPendingID, TRACK_Cutscene, streamPendingDemoID);
        streamPending = false;
        streamPendingID = 0;
        streamPendingDemoID = 0;
    }
    
    return HOOK_CONTINUE;
}

HookAction onDemoUpdate(ModContext*, void*, void*, void*) {
    if (g_inPrelaunch) {
        g_inPrelaunch = false;
    }

    if (g_introTrackPending) {
        playTrack(MISC_TITLE_SCREEN, TRACK_Misc, 33554557);
        g_introTrackPending = false;
    }

    if (gameOverPending && Z2DxGetStreamMgr().getStreamByIDAndType(MISC_GAME_OVER, TRACK_Misc) == nullptr) {
        playTrack(MISC_GAME_OVER, TRACK_Misc);
        gameOverPending = false;
    }

    return HOOK_CONTINUE;
}

HookAction onStreamStop(ModContext*, void* args, void*, void*) {
    JAIStream* stream = mods::arg<JAIStream*>(args, 0);
    switch (stream->field_0x290) {
        case 0:
        case 1:
        case 4:
            Z2DxGetStreamMgr().stopDemoMusic(stream->getID());
            break;
    }

    if (stream->field_0x2c6) {
        Z2DxGetStreamMgr().stopDemoMusic(stream->getID());
    }

    return HOOK_CONTINUE;
}

HookAction onStartSound(ModContext*, void* args, void*, void*) {
    JAISoundID id = mods::arg<JAISoundID>(args, 1);
    mods::log::debug("ID: {}", static_cast<u32>(id.id_.composite_));
    u32 demoID = static_cast<u32>(id.id_.composite_);

    // If BGM is currently playing, it needs to fade out
    Z2DxStream& primaryStream = Z2DxGetStreamMgr().getPrimaryStream();
    if (primaryStream.isPlaying()) {
        primaryStream.fadeOutStream(0.0f, 500);
    }

    Z2DxStream& secondaryStream = Z2DxGetStreamMgr().getSecondaryStream();
    if (secondaryStream.isPlaying()) {
        secondaryStream.fadeOutStream(0.0f, 500);
    }

    if (demoID == 33554557) {
        g_introTrackPending = true;
        return HOOK_CONTINUE;
    }

    for (const auto& [id, demo] : demoMap) {
        if (demoID == id) {
            setDemoStreamPending(demo, demoID);
            break;
        }
    }

    return HOOK_CONTINUE;
}

bool waitForOokMusic = false;

void onBgmStart(ModContext*, void* args, void*, void*) {
    if (waitForOokMusic) {
        return;
    }

    // If custom stream that is currently considered subBgm is still playing and is set to loop, fade it out now
    Z2DxStream& primaryStream = Z2DxGetStreamMgr().getPrimaryStream();
    if (primaryStream.getIsSubBgm() && primaryStream.getShouldLoop()) {
        mods::log::debug("Primary stream fade out started by onBgmStart");
        int64_t fadeOutDuration = primaryStream.getFadeOutTimeMs();
        Z2DxGetStreamMgr().getPrimaryStream().fadeOutStream(0.0f, fadeOutDuration != 0 ? fadeOutDuration : 1000);
    }

    Z2DxStream& secondaryStream = Z2DxGetStreamMgr().getSecondaryStream();
    if (secondaryStream.getIsSubBgm() && secondaryStream.getShouldLoop()) {
        mods::log::debug("Secondary stream fade out started by onBgmStart");
        int64_t fadeOutDuration = secondaryStream.getFadeOutTimeMs();
        Z2DxGetStreamMgr().getSecondaryStream().fadeOutStream(0.0f, fadeOutDuration != 0 ? fadeOutDuration : 1000);
    }

    u32 bgmID = mods::arg<u32>(args, 1);
    mods::log::debug("Starting bgm of ID: {}", bgmID);

    // I need a better way to check for day to night
    // (and vice versa) track transitions
    switch (bgmID) {
        // General Areas
        case Z2BGM_INDOOR_04:
            playTrack(GA_AGITHAS_CASTLE, TRACK_GeneralArea);
            break;

        case Z2BGM_CASTLE_TOWN:
            playTrack(GA_CASTLE_TOWN, TRACK_GeneralArea);
            break;

        case Z2BGM_INDOOR_03:
            playTrack(GA_CASTLE_TOWN_INTERIOR, TRACK_GeneralArea);
            break;

        case Z2BGM_SUB_DUNGEON:
            playTrack(GA_CAVE, TRACK_GeneralArea);
            break;

        case Z2BGM_SHOP_CELEB:
            playTrack(GA_CHUDLEYS_EMPORIUM, TRACK_GeneralArea);
            break;

        case Z2BGM_DEATH_MOUNTAIN01:
            playTrack(GA_DEATH_MOUNTAIN, TRACK_GeneralArea);
            break;

        case Z2BGM_RAKKA_HOUSE:
            playTrack(GA_FALBIS_HOUSE, TRACK_GeneralArea);
            break;

        case Z2BGM_FILONE_FOREST:
            playTrack(GA_FARON_WOODS, TRACK_GeneralArea);
            break;

        case Z2BGM_FORTUNE:
            playTrack(GA_FORTUNE_TELLER, TRACK_GeneralArea);
            break;

        case Z2BGM_DESERT:
            playTrack(GA_GERUDO_DESERT, TRACK_GeneralArea);
            break;

        case Z2BGM_FIELD_LINK_DAY:
            playTrack(GA_HYRULE_FIELD_DAY, TRACK_GeneralArea);
            break;

        case Z2BGM_FIELD_LINK_NIGHT:
            playTrack(GA_HYRULE_FIELD_NIGHT, TRACK_GeneralArea);
            break;

        case Z2BGM_INDOOR:
            playTrack(GA_INSIDE_A_HOUSE, TRACK_GeneralArea);
            break;

        case Z2BGM_DEATH_MOUNTAIN02:
            playTrack(GA_INSIDE_DEATH_MOUNTAIN, TRACK_GeneralArea);
            break;

        case Z2BGM_KAKARIKO:
            playTrack(GA_KAKARIKO_VILLAGE, TRACK_GeneralArea);
            break;

        case Z2BGM_CHURCH1:
        case Z2BGM_CHURCH2:
            playTrack(GA_KAKARIKO_SANCTUARY, TRACK_GeneralArea);
            break;

        case Z2BGM_LAKE:
            playTrack(GA_LAKE_HYLIA, TRACK_GeneralArea);
            break;

        case Z2BGM_HOLY_FOREST:
            playTrack(GA_LOST_WOODS, TRACK_GeneralArea);
            break;

        case Z2BGM_SHOP_MARO:
            playTrack(GA_MALO_MART, TRACK_GeneralArea);
            break;

        case Z2BGM_MINIGAME_ROOM:
            playTrack(GA_MINIGAME_ROOM, TRACK_GeneralArea);
            break;

        case Z2BGM_RANCH:
            playTrack(GA_ORDON_RANCH, TRACK_GeneralArea);
            break;

        case Z2BGM_TOAL_VILLEGE:
            playTrack(GA_ORDON_VILLAGE, TRACK_GeneralArea);
            break;

        case Z2BGM_TOAL_NIGHT:
            playTrack(GA_ORDON_VILLAGE_NIGHT, TRACK_GeneralArea);
            break;

        case Z2BGM_TWILIGHT:
            playTrack(GA_TWILIGHT, TRACK_GeneralArea);
            break;

        case Z2BGM_SHOP01:
            playTrack(GA_SHOP, TRACK_GeneralArea);
            break;

        case Z2BGM_SNOW_MOUNTAIN:
            playTrack(GA_SNOWPEAK, TRACK_GeneralArea);
            break;

        case Z2BGM_ZORA_VILLAGE:
            playTrack(GA_ZORA_DOMAIN, TRACK_GeneralArea);
            break;

        case Z2BGM_CARGO_GAME_TW:
            playTrack(GA_ZORA_RIVER_TW, TRACK_GeneralArea);
            break;

        case Z2BGM_TEMPLE_OF_TIME:
            playTrack(GA_TEMPLE_OF_TIME_ENTRANCE, TRACK_GeneralArea);
            break;

        // Dungeons
        case Z2BGM_DUNGEON_FOREST:
            playTrack(DUNG_FOREST_TEMPLE, TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV2:
            playTrack(DUNG_GORON_MINES, TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV3:
            playTrack(DUNG_LAKEBED_TEMPLE, TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV4:
            playTrack(DUNG_ARBITERS_GROUNDS, TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV5:
            playTrack(DUNG_SNOWPEAK_RUINS, TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV6:
            playTrack(DUNG_TEMPLE_OF_TIME, TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV7:
            playTrack(DUNG_CITY_IN_THE_SKY, TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV8:
            playTrack(DUNG_PALACE_OF_TWILIGHT, TRACK_Dungeon);
            break;

        case Z2BGM_DUNGEON_LV9_02:
            playTrack(DUNG_HYRULE_CASTLE_2, TRACK_Dungeon);
            break;

        // Bosses
        case Z2BGM_BOSSBABA_1:
            playTrack(BOSS_DIABABA_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_BOSSBABA_2:
            playTrack(BOSS_DIABABA_PHASE_2, TRACK_Boss);
            break;
        
        case Z2BGM_BOSSFIREMAN_0:
            playTrack(BOSS_FYRUS_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_BOSS_OCTAEEL_0:
            playTrack(BOSS_MORPHEEL_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_BOSS_OCTAEEL_1: {
            playTrack(BOSS_MORPHEEL_PHASE_2, TRACK_Boss);
            
            // Morpheel Intro 2 seems to take too long to hit automatic fade-out, so start that now
            Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_MORPHEEL_INTRO_2, TRACK_Boss);
            if (stream) {
                stream->fadeOutStream(0.0f, 1000);
            }
            break;
        }

        case Z2BGM_DRAGON_BTL01:
            playTrack(BOSS_ARGOROK_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_DRAGON_BTL02:
            playTrack(BOSS_ARGOROK_PHASE_2, TRACK_Boss);
            break;

        case Z2BGM_GOMA_BTL01:
            playTrack(BOSS_ARMOGOHMA_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_GOMA_BTL02:
            playTrack(BOSS_ARMOGOHMA_PHASE_2, TRACK_Boss);
            break;

        case Z2BGM_HARAGIGANT_BTL01:
            playTrack(BOSS_STALLORD_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_HARAGIGANT_BTL02:
            playTrack(BOSS_STALLORD_PHASE_2, TRACK_Boss);
            break;

        case Z2BGM_BOSS_SNOWWOMAN_0:
            playTrack(BOSS_BLIZZETA_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_BOSS_SNOWWOMAN_1:
            playTrack(BOSS_BLIZZETA_PHASE_2, TRACK_Boss);
            break;

        case Z2BGM_BOSS_ZANT:
            mods::log::debug("Playing Zant Music");
            playTrack(BOSS_ZANT_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_VS_GANON_01:
            playTrack(BOSS_PUPPET_ZELDA_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_VS_GANON_02:
            playTrack(BOSS_GANON_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_VS_GANON_04:
            playTrack(BOSS_GANONDORF_PHASE_1, TRACK_Boss);
            break;

        case Z2BGM_HIDDEN_VILLAGE:
            playTrack(GA_HIDDEN_VILLAGE, TRACK_GeneralArea);
            break;

        // Misc
        case Z2BGM_BRIDGE_ON_FIRE:
            playTrack(MISC_BRIDGE_ON_FIRE, TRACK_Misc);
            break;

        case Z2BGM_ROOM_2:
            playTrack(MISC_CHILDREN_TAKEN, TRACK_Misc);
            break;

        case Z2BGM_MENU_SELECT: // If Stream ID is 0x2000000 and version is GameCube
            playTrack(MISC_FILE_SELECT, TRACK_Misc);
            break;

        case Z2BGM_FISHING:
            playTrack(MISC_FISHING, TRACK_Misc);
            break;

        case Z2BGM_GAME_OVER:
            Z2DxGetStreamMgr().stopBgmMusic();
            gameOverPending = true;
            break;

        case Z2BGM_OUGI_TRAINING:
            playTrack(MISC_HIDDEN_SKILL_TRAINING, TRACK_Misc);
            break;

        case Z2BGM_MIDNA_SOS:
            playTrack(MISC_MIDNAS_LAMENT, TRACK_Misc);
            break;

        case Z2BGM_EVENT05:
            playTrack(MISC_MONKEY_CHASE, TRACK_Misc);
            break;

        case Z2BGM_LUTERA2:
            playTrack(MISC_RUTELA_2, TRACK_Misc);
            break;

        case Z2BGM_WCS_D01:
            playTrack(MISC_STAR_MINIGAME_INTRO, TRACK_Misc);
            break;
    }
}

void onProcessBgmFramework(ModContext*, void*, void*, void*) {
    bool duckBgm = false;
    bool duckReplacementStreams = false;

    // If music player is active and its 'duck' option is true, mute both regular
    // background music AND track replacement streams. Don't stop the streams, as
    // if the music player is stopped or 'duck' option is false, replacement/original audio should play.
    if (Z2DxGetStreamMgr().checkStreamPlaying(StreamType::MUSIC_PLAYER) && !checkMpDuck()) {
        duckBgm = true;
        duckReplacementStreams = true;
    }

    if (duckBgm) {
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(0.0f, 0);
        Z2GetAudioMgr()->mSoundMgr.getStreamMgr()->getParams()->moveVolume(0.0f, 0);
    }

    if (waitForOokMusic) {
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(0.0f, 0);
    }
}

int64_t g_argorokPhase2BypassCounter{0};

HookAction onBgmStop(ModContext*, void* args, void*, void*) {
    Z2SeqMgr* seqMgr = mods::arg<Z2SeqMgr*>(args, 0);
    u32 fadeTimeFrames = mods::arg<u32>(args, 1);
    int64_t fadeDuration = (static_cast<int64_t>(fadeTimeFrames) / 30) * 1000;
    Z2DxStream& primaryStream = Z2DxGetStreamMgr().getPrimaryStream();
    Z2DxStream& secondaryStream = Z2DxGetStreamMgr().getSecondaryStream();
    bool bypassPrimaryStop = false;
    bool bypassSecondaryStop = false;

    Z2DxGetStreamMgr().setCurrentlyFadingOgBgmID(seqMgr->getMainBgmID());
    mods::log::debug("Currently fading Og Bgm ID: {}", Z2DxGetStreamMgr().getCurrentlyFadingOgBgmID());
    mods::log::debug("Calculated fade duration: {}", fadeDuration);

    // Argorok Phase 2 was giving me trouble, so just bypass the stop 2 times
    if (primaryStream.getStreamID() == BOSS_ARGOROK_PHASE_2) {
        if (g_argorokPhase2BypassCounter != 2) {
            g_argorokPhase2BypassCounter++;
            bypassPrimaryStop = true;
        } else {
            g_argorokPhase2BypassCounter = 0;
        }
    }

    if (secondaryStream.getStreamID() == BOSS_ARGOROK_PHASE_2) {
        if (g_argorokPhase2BypassCounter != 2) {
            g_argorokPhase2BypassCounter++;
            bypassSecondaryStop = true;
        } else {
            g_argorokPhase2BypassCounter = 0;
        }
    }

    // King Bulblin 2nd encounter was getting skipped for stopping
    if (primaryStream.getStreamID() == MB_KING_BULBLIN_2) {
        primaryStream.fadeOutStream(0.0f, fadeDuration);
    } else if (secondaryStream.getStreamID() == MB_KING_BULBLIN_2) {
        secondaryStream.fadeOutStream(0.0f, fadeDuration);
    }

    if (!primaryStream.getIsSubBgm() && !bypassPrimaryStop) {
        mods::log::debug("Primary Stream: Fade-out caused by bgmStop");
        primaryStream.fadeOutStream(0.0f, fadeDuration);
    }

    if (!secondaryStream.getIsSubBgm() && !bypassSecondaryStop) {
        mods::log::debug("Secondary Stream: Fade-out caused by bgmStop");
        secondaryStream.fadeOutStream(0.0f, fadeDuration);
    }

    return HOOK_CONTINUE;
}

HookAction onSubBgmStart(ModContext*, void* args, void*, void*) {
    u32 bgmID = mods::arg<u32>(args, 1);

    if (bgmID == -1) {
        return HOOK_CONTINUE;
    }

    switch (bgmID) {
        // General Areas
        case Z2BGM_HIDDEN_VIL_D1:
            playSubTrack(GA_HIDDEN_VILLAGE_INTRO, TRACK_GeneralArea);
            break;
        
        case Z2BGM_BOSSBABA_0:
            playSubTrack(BOSS_DIABABA_INTRO, TRACK_Boss);
            break;

        case Z2BGM_BOSSFIREMAN_1:
            playSubTrack(BOSS_FYRUS_INTRO, TRACK_Boss);
            break;

        case Z2BGM_BOSS_OCTAEEL_D01:
            playSubTrack(BOSS_MORPHEEL_INTRO_1, TRACK_Boss);
            break;

        case Z2BGM_BOSS_OCTAEEL_D02:
            playSubTrack(BOSS_MORPHEEL_INTRO_2, TRACK_Boss);
            break;

        case Z2BGM_DRAGON_D01:
            playSubTrack(BOSS_ARGOROK_INTRO_1, TRACK_Boss);
            break;
            
        case Z2BGM_DRAGON_D02:
            playSubTrack(BOSS_ARGOROK_INTRO_2, TRACK_Boss);
            break;

        case Z2BGM_GOMA_D01:
            playSubTrack(BOSS_ARMOGOHMA_INTRO, TRACK_Boss);
            break;

        case Z2BGM_HARAGIGANT_D01:
            playSubTrack(BOSS_STALLORD_INTRO_1, TRACK_Boss);
            break;

        case Z2BGM_HARAGIGANT_D02:
            playSubTrack(BOSS_STALLORD_INTRO_2, TRACK_Boss);
            break;

        case Z2BGM_BOSS_SNOWWOMAN_D1:
            playSubTrack(BOSS_BLIZZETA_INTRO, TRACK_Boss);
            break;

        // Minibosses
        case Z2BGM_BOOMERAMG_MONKEY:
            waitForOokMusic = false;
            playSubTrack(MB_OOK_BATTLE, TRACK_Miniboss);
            break;

        case Z2BGM_FACE_OFF_BATTLE:
            playSubTrack(MB_KING_BULBLIN_2, TRACK_Miniboss);
            break;

        case Z2BGM_MAGNE_GORON_D01:
            playSubTrack(MB_DANGORO_INTRO, TRACK_Miniboss);
            break;

        case Z2BGM_MAGNE_GORON:
            playSubTrack(MB_DANGORO_BATTLE, TRACK_Miniboss);
            break;

        case Z2BGM_MAGNE_GORON_D02:
            playSubTrack(MB_DANGORO_END, TRACK_Miniboss);
            break;

        case Z2BGM_YAMIMUSHI_B_D01:
            playSubTrack(MB_TWILIT_BLOAT_INTRO, TRACK_Miniboss);
            break;

        case Z2BGM_FACE_OFF_BATTLE2:
            playSubTrack(MB_KING_BULBLIN_3, TRACK_Miniboss);
            break;

        case Z2BGM_DEKUTOAD_D01:
            playSubTrack(MB_DEKU_TOAD_INTRO, TRACK_Miniboss);
            break;

        case Z2BGM_DEKUTOAD:
            playSubTrack(MB_DEKU_TOAD_BATTLE, TRACK_Miniboss);
            break;

        case Z2BGM_FACE_OFF_BATTLE3:
            playSubTrack(MB_KING_BULBLIN_4, TRACK_Miniboss);
            break;

        case Z2BGM_VARIANT:
            playSubTrack(MB_DEATH_SWORD_BATTLE, TRACK_Miniboss);
            break;

        case Z2BGM_IB_MBOSS_D01:
            playSubTrack(MB_DARKHAMMER_INTRO, TRACK_Miniboss);
            break;

        case Z2BGM_IB_MBOSS:
            playSubTrack(MB_DARKHAMMER_BATTLE, TRACK_Miniboss);
            break;

        case Z2BGM_TN_MBOSS:
            playSubTrack(MB_DARKNUT_BATTLE, TRACK_Miniboss);
            break;

        case Z2BGM_GG_MBOSS_D01:
            playSubTrack(MB_AERALFOS_INTRO, TRACK_Miniboss);
            break;

        case Z2BGM_GG_MBOSS:
            playSubTrack(MB_AERALFOS_BATTLE, TRACK_Miniboss);
            break;

        case Z2BGM_P_ZANT:
            playSubTrack(MB_PHANTOM_ZANT_BATTLE, TRACK_Miniboss);
            break;

        case Z2BGM_TN_MBOSS_LV9:
            playSubTrack(MB_DARKNUT_HYRULE_CASTLE_BATTLE, TRACK_Miniboss);
            break;


        // Misc
        case Z2BGM_COWBOY_GAME:
            playSubTrack(MISC_GOATS_MINIGAME, TRACK_Misc);
            break;

        case Z2BGM_WILD_GOAT:
            playSubTrack(MISC_WILD_GOAT, TRACK_Misc);
            break;

        case Z2BGM_OBACHAN:
            playSubTrack(MISC_OOCOOS_THEME, TRACK_Misc);
            break;

        case Z2BGM_RIVER_GAME:
            playSubTrack(MISC_RIVER_MINIGAME, TRACK_Misc);
            break;

        case Z2BGM_RIVER_GAME_00:
            playSubTrack(MISC_CANOE_RIDE, TRACK_Misc);
            break;

        case Z2BGM_EVENT01:
            playSubTrack(MISC_SWORD_TUTORIAL, TRACK_Misc);
            break;

        case Z2BGM_SUMOMO:
            // Need to handle distance stuff
            // playSubTrack(MISC_PLUMM_MUSIC, TRACK_Misc);
            break;

        case Z2BGM_SUMO:
            playSubTrack(MISC_SUMO_WRESTLING, TRACK_Misc);
            break;

        case Z2BGM_SUMO_D1:
            playSubTrack(MISC_SUMO_WRESTLING_INTRO_1, TRACK_Misc);
            break;

        case Z2BGM_SUMO_D02:
            playSubTrack(MISC_SUMO_WRESTLING_INTRO_2, TRACK_Misc);
            break;

        case Z2BGM_WCS_GAME:
            playSubTrack(MISC_STAR_MINIGAME, TRACK_Misc);
            break;

        case Z2BGM_SNOWBOARD_WIN:
            playSubTrack(MISC_SNOWBOARD_WIN, TRACK_Misc);
            break;

        case Z2BGM_SNOWBOARD_LOSE:
            playSubTrack(MISC_SNOWBOARD_LOSE, TRACK_Misc);
            break;

        case Z2BGM_RODEO:
            playSubTrack(MISC_TAMING_EPONA, TRACK_Misc);
            break;

        case Z2BGM_STATUE_GAME:
            playSubTrack(MISC_STATUE_PUZZLE, TRACK_Misc);
            break;

        case Z2BGM_FISHING_HIT:
            playSubTrack(MISC_FISH_ON, TRACK_Misc);
            break;

        case Z2BGM_LUTERA1:
            playSubTrack(MISC_RUTELA_1, TRACK_Misc); // Get better idea of difference between 1 & 2
            break;

        case Z2BGM_SNOW_BOARD:
            playSubTrack(MISC_SNOWBOARDING, TRACK_Misc);
            break;

        case Z2BGM_KOROKORO_GAME: // check this one
            playSubTrack(MISC_ROLL_GOAL_MINIGAME, TRACK_Misc);
            break;

        case Z2BGM_POSTMAN: { // Need to handle pausing Hyrule Field music
            Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(GA_HYRULE_FIELD_DAY, TRACK_GeneralArea);
            if (stream) {
                stream->fadeToPause(1000);
            }
            playSubTrack(MISC_POSTMAN, TRACK_Misc);
            break;
        }

        case Z2BGM_TARO_RESCUE:
            playSubTrack(MISC_TALO_RESCUED, TRACK_Misc);
            break;


        // Fanfare
        case Z2BGM_OPEN_BOX:
            playSubTrack(FF_BIG_KEY_CHEST, TRACK_Fanfare);
            break;

        case Z2BGM_HEART_GET:
            playSubTrack(FF_HEART_CONTAINER, TRACK_Fanfare);
            break;

        case Z2BGM_ITEM_GET:
            playSubTrack(FF_ITEM_GET, TRACK_Fanfare);
            break;

        case Z2BGM_FISHING_BARE:
            playSubTrack(FF_FISHING_MISS, TRACK_Fanfare);
            break;

        case Z2BGM_FISHING_GET1:
            playSubTrack(FF_FISHING_NEW_RECORD, TRACK_Fanfare);
            break;

        case Z2BGM_FISHING_GET2:
            playSubTrack(FF_FISHING_AVERAGE, TRACK_Fanfare);
            break;

        case Z2BGM_FISHING_GET3:
            playSubTrack(FF_FISHING_GARBAGE, TRACK_Fanfare);
            break;

        case Z2BGM_ITEM_GET_MINI:
            playSubTrack(FF_ITEM_GET_MINI, TRACK_Fanfare);
            break;

        case Z2BGM_ITEM_GET_INSECT:
            playSubTrack(FF_GET_GOLDEN_INSECT, TRACK_Fanfare);
            break;

        case Z2BGM_ITEM_GET_SMELL:
            playSubTrack(FF_GET_SCENT, TRACK_Fanfare);
            break;

        case Z2BGM_ITEM_GET_POU:
            playSubTrack(FF_GET_POE, TRACK_Fanfare);
            break;

        case Z2BGM_MINIGAME_WIN01:
            playSubTrack(FF_HERDING_GAME_WON, TRACK_Fanfare);
            break;

        case Z2BGM_MINIGAME_WIN02:
            playSubTrack(FF_STAR_GAME_WON, TRACK_Fanfare);
            break;

        case Z2BGM_ITEM_GET_ME_S:
            playSubTrack(FF_GET_SMALL_RUPEE, TRACK_Fanfare);
            break;

        case Z2BGM_KOMONJO_GET_INTRO:
            playSubTrack(FF_GET_SKY_CHARACTER, TRACK_Fanfare);
            break;

        case Z2BGM_ITEM_GET_ME:
            playSubTrack(FF_GET_NEW_RUPEE, TRACK_Fanfare);
            break;

        // Wolf
        case Z2BGM_HOWL_TOBIKUSA:
            playSubTrack(WOLF_HAWK_GRASS, TRACK_Wolf);
            break;

        case Z2BGM_HOWL_UMAKUSA:
            playSubTrack(WOLF_EPONAS_SONG, TRACK_Wolf);
            break;

        case Z2BGM_HOWL_ZELDASONG:
            playSubTrack(WOLF_ZELDAS_LULLABY, TRACK_Wolf);
            break;

        case Z2BGM_HOWL_LIGHT_PRLD:
            playSubTrack(WOLF_PRELUDE_OF_LIGHT, TRACK_Wolf);
            break;
    }

    return HOOK_CONTINUE;
}

HookAction onSubBgmStop(ModContext*, void* args, void*, void*) {
    Z2SeqMgr* seqMgr = mods::arg<Z2SeqMgr*>(args, 0);

    Z2DxGetStreamMgr().setCurrentlyFadingOgSubBgmID(seqMgr->getSubBgmID());
    mods::log::debug("Currently fading Og Sub Bgm ID: {}", Z2DxGetStreamMgr().getCurrentlyFadingOgSubBgmID());

    // mods::log::debug("Inside subBgmStop");

    // If postman music is playing, fade back in custom hyrule field music if paused
    if (seqMgr) {
        if (seqMgr->getSubBgmID() == Z2BGM_POSTMAN) {
            Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(GA_HYRULE_FIELD_DAY, TRACK_GeneralArea);
            if (stream) {
                if (stream->isPaused()) {
                    stream->resumeStream(1000);
                }
            }
        }
    }

    if (Z2DxGetStreamMgr().getPrimaryStream().getIsSubBgm()) {
        mods::log::debug("Primary Stream: Fade-out caused by subBgmStop");
        Z2DxGetStreamMgr().getPrimaryStream().fadeOutStream(0.0f, Z2DxGetStreamMgr().getPrimaryStream().getFadeOutTimeMs());
    }

    if (Z2DxGetStreamMgr().getSecondaryStream().getIsSubBgm()) {
        mods::log::debug("Secondary Stream: Fade-out caused by subBgmStop");
        Z2DxGetStreamMgr().getSecondaryStream().fadeOutStream(0.0f, Z2DxGetStreamMgr().getSecondaryStream().getFadeOutTimeMs());
    }

    return HOOK_CONTINUE;
}

bool g_isBattleMusicActive{false};

HookAction onStartBattleBgm(ModContext*, void* args, void*, void*) {
    mods::log::debug("Starting battle bgm");
    Z2DxStream& primaryStream = Z2DxGetStreamMgr().getPrimaryStream();
    Z2DxStream& secondaryStream = Z2DxGetStreamMgr().getSecondaryStream();
    if (primaryStream.isPlaying()) {
        mods::log::debug("Primary stream playing");
        primaryStream.fadeToPause(1000);
    } else if (secondaryStream.isPlaying()) {
        mods::log::debug("Secondary stream playing");
        secondaryStream.fadeToPause(1000);
    }

    if (Z2GetAudioMgr()->isInDarkness() || Z2GetAudioMgr()->isTwilightBattle()) {
        playSubTrack(MISC_ENEMY_TWILIGHT, TRACK_Misc);
    } else {
        playSubTrack(MISC_ENEMY_MUSIC, TRACK_Misc);
    }

    return HOOK_CONTINUE;
}

HookAction onBattleBgmFramework(ModContext*, void* args, void*, void*) {
    Z2SeqMgr* seqMgr = mods::arg<Z2SeqMgr*>(args, 0);

    if (seqMgr->getSubBgmID() == Z2BGM_BATTLE_NORMAL || seqMgr->getSubBgmID() == Z2BGM_BATTLE_TWILIGHT) {
        g_isBattleMusicActive = true;
    }

    if (g_isBattleMusicActive) {
        if (seqMgr->getSubBgmID() != Z2BGM_BATTLE_NORMAL && seqMgr->getSubBgmID() != Z2BGM_BATTLE_TWILIGHT) {
            Z2DxStream& primaryStream = Z2DxGetStreamMgr().getPrimaryStream();
            Z2DxStream& secondaryStream = Z2DxGetStreamMgr().getSecondaryStream();

            if (primaryStream.isPaused()) {
                primaryStream.resumeStream(1000);
            } else if (secondaryStream.isPaused()) {
                secondaryStream.resumeStream(1000);
            }

            Z2DxStream* battleStream = Z2DxGetStreamMgr().getStreamByIDAndType(MISC_ENEMY_MUSIC, TRACK_Misc);
            Z2DxStream* battleTwStream = Z2DxGetStreamMgr().getStreamByIDAndType(MISC_ENEMY_TWILIGHT, TRACK_Misc);
            if (battleStream) {
                battleStream->fadeOutStream(0.0f, 1000);
            }

            if (battleTwStream) {
                battleTwStream->fadeOutStream(0.0f, 1000);
            }

            g_isBattleMusicActive = false;
        }
    }

    return HOOK_CONTINUE;
}

HookAction onBgmStreamPlay(ModContext*, void* args, void*, void*) {
    mods::log::debug("Beginning stream");
    Z2SeqMgr* seqMgr = mods::arg<Z2SeqMgr*>(args, 0);
    if (!seqMgr) {
        return HOOK_CONTINUE;
    }

    switch (seqMgr->getStreamBgmID()) {
        case 0x02000003: // ???
            break;

        case 0x2000000: // File select music
            playTrack(MISC_FILE_SELECT, TRACK_Misc);
            break;

        case 0x2000004: // ???
            break;

        // case 0x200000A: // ???
        //     break;

        case 0x200000D:
            mods::log::debug("Playing Ook Intro");
            waitForOokMusic = true;
            playTrack(MB_OOK_INTRO, TRACK_Miniboss);
            break;

        case 0x200000E:
            playTrack(MB_OOK_END, TRACK_Miniboss);
            break;

        case 0x200000F:
            // playTrack(DEMO_PRE_BRIDGE_OF_ELDIN_FIGHT, TRACK_Cutscene);
            break;

        case 0x2000010:
            // playTrack(DEMO_POST_BRIDGE_OF_ELDIN_FIGHT, TRACK_Cutscene);
            break;

        case 0x2000016:
            playTrack(BOSS_DIABABA_END, TRACK_Boss);
            break;

        case 0x200001E:
            playTrack(BOSS_FYRUS_END, TRACK_Boss);
            break;

        case 0x2000020:
            playTrack(BOSS_MORPHEEL_END, TRACK_Boss);
            break;

        case 0x2000023: // ???
            break;

        case 0x2000037: // ???
            break;

        case 0x2000038:
            // playTrack(MISC_CUTSCENE_GET_JINGLE, TRACK_Misc);
            break;

        case 0x200003F:
            playTrack(MISC_GREAT_FAIRY, TRACK_Misc);
            break;

        case 0x2000041:
            // playTrack(MISC_PHANTOM_ZANT_INTRO_1, TRACK_Misc);
            break;

        case 0x2000042:
            // playTrack(MISC_PHANTOM_ZANT_INTRO_2, TRACK_Misc);
            break;

        case 0x2000048:
            playTrack(BOSS_STALLORD_END, TRACK_Boss);
            break;

        case 0x2000049:
            playTrack(BOSS_ARGOROK_END, TRACK_Boss);
            break;

        case 0x200004E:
            // playTrack(MISC_ARMOGOHMA_POST_PHASE_1, TRACK_Misc);
            break;

        case 0x200004F:
            playTrack(BOSS_ARMOGOHMA_END, TRACK_Boss);
            break;

        case 0x2000055: // ???
            break;

        case 0x2000059:
            playTrack(BOSS_BLIZZETA_END, TRACK_Boss);
            break;

        case 0x200005A:
            playTrack(MISC_YETO_AND_YETA, TRACK_Misc);
            break;

        case 0x200005B:
            playTrack(MISC_POST_YETO_AND_YETA, TRACK_Misc);
            break;

        case 0x200005C: // ???
            break;
            
        case 0x200005D:
            playTrack(BOSS_GANONDORF_HORSEBACK_PHASE_1, TRACK_Boss);
            break;

        case 0x200005E: // ???
            break;

        case 0x200005F: // ??? - spirit.ast
            break;

        case 0x2000062:
            playTrack(BOSS_GANON_INTRO, TRACK_Boss);
            break;

        case 0x200007C: // ??? - church_d01.ast
            break;
    }

    return HOOK_CONTINUE;
}

void onDiababaDemoCamera(ModContext*, void* args, void*, void*) {
    b_bq_class* diababa = mods::arg<b_bq_class*>(args, 0);
    if (diababa->mDemoMode == 35 && diababa->mDemoModeTimer == 40) {
        mods::log::debug("Going back to phase 2 music");
        playTrack(BOSS_DIABABA_PHASE_2, TRACK_Boss);
        Z2DxSetBgmStatus(-1);
    }
}

int64_t g_diababaPhaseCount{0};
int64_t g_ganonChangeBgmStatusTimer{0};

HookAction onChangeBgmStatus(ModContext*, void* args, void*, void*) {
    Z2SeqMgr* seqMgr = mods::arg<Z2SeqMgr*>(args, 0);
    s32 status = mods::arg<s32>(args, 1);

    // Timer to delay transition between Ganon Battle and Ganon Warp. Just sounds better
    if (seqMgr->getMainBgmID() == Z2BGM_VS_GANON_02 && g_ganonChangeBgmStatusTimer != 20) {
        g_ganonChangeBgmStatusTimer++;
        return HOOK_CONTINUE;
    }

    if (Z2DxGetBgmStatus() == status) {
        return HOOK_CONTINUE;
    }

    // Ganondorf Duel
    if (seqMgr->getMainBgmID() == Z2BGM_VS_GANON_04) {
        switch (status) {
            case 1:
            case 5:
            case 7:
                if (Z2DxGetBgmStatus() == 20) {
                    return HOOK_CONTINUE;
                } else {
                    Z2DxSetBgmStatus(20); // Arbitrary Ganondorf Duel status
                }
                break;

            case 3:
                if (Z2DxGetBgmStatus() == 10) {
                    return HOOK_CONTINUE;
                } else {
                    Z2DxSetBgmStatus(10); // Arbitrary Ganondorf Battle status
                }
                break;
        }
    } else {
        Z2DxSetBgmStatus(status);
    }

    mods::log::debug("Changing bgm status to: {}", status);

    if (seqMgr) {
        switch (seqMgr->getMainBgmID()) {
            case Z2BGM_BOSSBABA_2:  // Diababa
                if (!Z2DxGetConfig().getDynamicDiababaMusic()) {
                    break;
                }

                switch (status) {
                    case 1: // Diababa Phase 2 --> Ook Appears | Diababa Vuln --> Diababa Phase 2
                        if (g_diababaPhaseCount == 0) {
                            mods::log::debug("Playing ook appears music");
                            Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_DIABABA_PHASE_2, TRACK_Boss);
                            if (stream) {
                                stream->fadeOutStream(0.0f, 500);
                            }
                            playTrack(BOSS_DIABABA_OOK_APPEARS, TRACK_Boss);
                            g_diababaPhaseCount++;
                        } else {
                            // Resume phase 2 boss music and fade out vuln music
                            Z2DxStream* vulnStream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_DIABABA_VULN, TRACK_Boss);
                            if (vulnStream) {
                                mods::log::debug("Fading out vuln stream");
                                vulnStream->fadeOutStream(0.0f, 500);
                            }

                            Z2DxStream* bossMusicStream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_DIABABA_PHASE_2, TRACK_Boss);
                            if (bossMusicStream) {
                                bossMusicStream->resumeStream(500);
                            }
                        }
                        break;

                    case 2: // Diababa Phase 2 --> Diababa Vuln
                        // Play Diababa vulnerable music
                        mods::log::debug("Starting vulnerable music");
                        Z2DxStream* bossMusicStream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_DIABABA_PHASE_2, TRACK_Boss);
                        if (bossMusicStream) {
                            bossMusicStream->fadeToPause(500);
                        }
                        playTrack(BOSS_DIABABA_VULN, TRACK_Boss);
                }
                break;

            case Z2BGM_BOSSFIREMAN_0:   // Fyrus
                if (!Z2DxGetConfig().getDynamicFyrusMusic()) {
                    break;
                }

                switch (status) {
                    case 1: { // Fyrus Phase 1 --> Fyrus Vuln
                        // Play Fyrus vulnerable music
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_FYRUS_PHASE_1, TRACK_Boss);
                        if (stream) {
                            stream->fadeToPause(1500);
                        }

                        playTrack(BOSS_FYRUS_VULN, TRACK_Boss);
                        break;
                    }

                    case 2: { // Fyrus Vuln --> Fyrus Phase 1
                        // Play Fyrus phase 1 music
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_FYRUS_VULN, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1500);
                        }

                        Z2DxStream* bossMusicStream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_FYRUS_PHASE_1, TRACK_Boss);
                        if (bossMusicStream) {
                            bossMusicStream->resumeStream(1500);
                        }
                    }
                }
                break;

            case Z2BGM_BOSS_OCTAEEL_1:  // Morpheel
                if (!Z2DxGetConfig().getDynamicMorpheelMusic()) {
                    break;
                }

                switch (status) {
                    case 1: { // Morpheel Vuln --> Morpheel Phase 2
                        // Play Morpheel phase 2 music
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_MORPHEEL_VULN, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1500);
                        }

                        Z2DxStream* bossMusicStream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_MORPHEEL_PHASE_2, TRACK_Boss);
                        if (bossMusicStream) {
                            bossMusicStream->resumeStream(1500);
                        }
                        break;
                    }

                    case 2: { // Morpheel Phase 2 --> Morpheel Vuln
                        // Play Morpheel vulnerable music
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_MORPHEEL_PHASE_2, TRACK_Boss);
                        if (stream) {
                            stream->fadeToPause(1500);
                        }

                        mods::log::debug("Attempting to play Morpheel vuln music");
                        playTrack(BOSS_MORPHEEL_VULN, TRACK_Boss);
                    }
                }
                break;

            case Z2BGM_HARAGIGANT_BTL02:
                if (!Z2DxGetConfig().getDynamicStallordMusic()) {
                    break;
                }

                switch (status) {
                    case 1: { // Stallord Vuln --> Stallord Phase 2
                        // Play Stallord phase 2 music
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_STALLORD_VULN, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1500);
                        }

                        Z2DxStream* bossMusicStream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_STALLORD_PHASE_2, TRACK_Boss);
                        if (bossMusicStream) {
                            bossMusicStream->resumeStream(1500);
                        }
                        break;
                    }

                    case 2: { // Stallord Phase 2 --> Stallord Vuln
                        // Play Stallord vulnerable music
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_STALLORD_PHASE_2, TRACK_Boss);
                        if (stream) {
                            stream->fadeToPause(1500);
                        }

                        playTrack(BOSS_STALLORD_VULN, TRACK_Boss);
                    }
                }
                break;

            case Z2BGM_GOMA_BTL01:
                if (!Z2DxGetConfig().getDynamicArmogohmaMusic()) {
                    break;
                }

                switch (status) {
                    case 1: { // Armogohma Phase 1 --> Vuln
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ARMOGOHMA_PHASE_1, TRACK_Boss);
                        if (stream) {
                            stream->fadeToPause(1500);
                        }

                        playTrack(BOSS_ARMOGOHMA_VULN, TRACK_Boss);
                        break;
                    }

                    case 2: {// Vuln --> Armogohma Phase 1
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ARMOGOHMA_VULN, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1500);
                        }

                        Z2DxStream* bossMusicStream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ARMOGOHMA_PHASE_1, TRACK_Boss);
                        if (bossMusicStream) {
                            bossMusicStream->resumeStream(1500);
                        }
                    }
                }
                break;

            case Z2BGM_DRAGON_BTL02:
                if (!Z2DxGetConfig().getDynamicArgorokMusic()) {
                    break;
                }

                switch (status) {
                    case 1: {// Vuln --> Argorok Phase 2
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ARGOROK_VULN, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1500);
                        }

                        Z2DxStream* bossMusicStream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ARGOROK_PHASE_2, TRACK_Boss);
                        if (bossMusicStream) {
                            bossMusicStream->resumeStream(1500);
                        }
                        break;
                    }

                    case 2: { // Argorok Phase 2 --> Vuln
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ARGOROK_PHASE_2, TRACK_Boss);
                        if (stream) {
                            stream->fadeToPause(1500);
                        }

                        playTrack(BOSS_ARGOROK_VULN, TRACK_Boss);
                    }
                }
                break;

            case Z2BGM_BOSS_ZANT:
                switch (status) {
                    case 13: {
                        Z2DxStream* stream = Z2DxGetStreamMgr().getZantBattleStream();
                        if (stream) {
                            stream->startMove(1000, stream->getVolume() / 2.0f);
                        }
                        break;
                    }

                    case 8: { // Goron Mines Phase
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ZANT_PHASE_1, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1500);
                        }

                        playTrack(BOSS_ZANT_PHASE_2, TRACK_Boss);
                        break;
                    }

                    case 9: { // Lakebed Phase
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ZANT_PHASE_2, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1500);
                        }

                        playTrack(BOSS_ZANT_PHASE_3, TRACK_Boss);
                        break;
                    }

                    case 10: { // Ook Phase
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ZANT_PHASE_3, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1500);
                        }

                        playTrack(BOSS_ZANT_PHASE_4, TRACK_Boss);
                        break;
                    }

                    case 11: { // Blizzeta Phase
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ZANT_PHASE_4, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1500);
                        }

                        playTrack(BOSS_ZANT_PHASE_5, TRACK_Boss);
                        break;
                    }

                    case 12: {
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_ZANT_PHASE_5, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1500);
                        }

                        playTrack(BOSS_ZANT_PHASE_6, TRACK_Boss);
                    }
                }
                break;

            case Z2BGM_VS_GANON_02:
                if (!Z2DxGetConfig().getDynamicGanonMusic()) {
                    break;
                }

                switch (status) {
                    case 0: { // Ganon warp --> Ganon battle
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_GANON_WARP, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1000);
                        }

                        Z2DxStream* bossMusicStream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_GANON_PHASE_1, TRACK_Boss);
                        if (bossMusicStream && bossMusicStream->isPaused()) {
                            bossMusicStream->resumeStream(1000);
                        }

                        g_ganonChangeBgmStatusTimer = 0;
                        break;
                    }

                    case 1: { // Ganon battle --> Ganon warp
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_GANON_PHASE_1, TRACK_Boss);
                        if (stream) {
                            stream->fadeToPause(1000);
                        }

                        playTrack(BOSS_GANON_WARP, TRACK_Boss);
                        g_ganonChangeBgmStatusTimer = 0;
                    }
                }
                break;

            case Z2BGM_VS_GANON_04:
                if (!Z2DxGetConfig().getDynamicGanondorfMusic()) {
                    break;
                }

                switch (status) {
                    case 1: { // Ganondorf Battle --> Duel
                        playTrack(BOSS_GANONDORF_DUEL, TRACK_Boss);

                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_GANONDORF_PHASE_1, TRACK_Boss);
                        if (stream) {
                            stream->fadeToPause(1000);
                        }
                    }
                    break;

                    case 3: { // Duel --> Ganondorf Battle
                        Z2DxStream* stream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_GANONDORF_DUEL, TRACK_Boss);
                        if (stream) {
                            stream->fadeOutStream(0.0f, 1000);
                        }

                        Z2DxStream* bossMusicStream = Z2DxGetStreamMgr().getStreamByIDAndType(BOSS_GANONDORF_PHASE_1, TRACK_Boss);
                        if (bossMusicStream && bossMusicStream->isPaused()) {
                            bossMusicStream->resumeStream(1000);
                        }
                    }
                }
                break;

            // Ganondorf
            // 7 = duel
            // 8 = normal
        }
    }

    return HOOK_CONTINUE;
}

ModResult HooksManager::initialize(ModError* error) {
    ModResult result = MOD_OK;
    POST_HOOK(BgmStart, onBgmStart, "Failed to post-hook bgmStart");
    PRE_HOOK(BgmStop, onBgmStop, "Failed to hook bgmStop");
    PRE_HOOK(SubBgmStart, onSubBgmStart, "Failed to hook subBgmStart");
    PRE_HOOK(SubBgmStop, onSubBgmStop, "Failed to hook subBgmStop");
    PRE_HOOK(StartBattleBgm, onStartBattleBgm, "Failed to hook startBattleBgm");
    PRE_HOOK(BattleBgmFramework, onBattleBgmFramework, "Failed to hook stopBattleBgm");
    PRE_HOOK(BgmStreamPlay, onBgmStreamPlay, "Failed to hook bgmStreamPlay");
    PRE_HOOK(ChangeBgmStatus, onChangeBgmStatus, "Failed to hook changeBgmStatus");
    POST_HOOK(ProcessBgmFramework, onProcessBgmFramework, "Failed to hook processBgmFramework");
    PRE_HOOK(StartSound, onStartSound, "Failed to hook startSound");
    PRE_HOOK(StreamStop, onStreamStop, "Failed to hook streamStop");
    PRE_HOOK(DemoUpdate, onDemoUpdate, "Failed to hook update");
    POST_HOOK(DiababaDemoCamera, onDiababaDemoCamera, "Failed to hook Diababa demoCamera");
    PRE_HOOK(JAIStreamMgr_mixOut_, onMixOut, "Failed to hook mixOut");
    return result;
}