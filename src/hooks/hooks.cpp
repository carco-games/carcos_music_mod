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

DEFINE_HOOK(&Z2SeqMgr::bgmStart, BgmStart);

ModResult HookManager::addHooks() {
    // Add all hooks here in order to have fewer lines in mod_initialize
    // for hook registration
    HookOptions options{};
    options.userdata = this;
    if (mods::hook::replace<BgmStart>(onBgmStartCallback, &options) != MOD_OK) {
        mods::log::debug("");
    }

    return MOD_OK;
}

void HookManager::onBgmStartCallback(ModContext* mod_ctx, void* args, void* retval, void* userdata) {
    auto* self = static_cast<HookManager*>(userdata);
    self->onBgmStart(mod_ctx, args, retval, userdata);
}

void HookManager::onBgmStart(ModContext*, void* args, void* retval, void* userdata) {
    // Get param references
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    u32 bgmID = mods::arg<u32>(args, 1);
    u32 fadeTime = mods::arg<u32>(args, 2);
    s32& param_2 = mods::arg_ref<s32>(args, 3);

    DUSK_AUDIO_SKIP();

    switch(bgmID) {
        case 0xFFFFFFFF:
            return;
        case 0x200005D:
            seqMgr.bgmAllUnMute(33);
            seqMgr.bgmStreamPrepare(0x200005d);
            seqMgr.bgmStreamPlay();
            return;
        case Z2BGM_BOSSBABA_1:
            param_2 = 1;
            seqMgr.mMainBgmMaster.forceIn();
            break;
        case Z2BGM_GAME_OVER:
            if (seqMgr.getMainBgmID() == bgmID) {
                return;
            }
            Z2GetSceneMgr()->setInGame(false);
            Z2GetSceneMgr()->setSceneExist(false);
            seqMgr.setBattleBgmOff(true);
            Z2GetSoundMgr()->getSeqMgr()->stop(0);
            Z2GetSoundMgr()->getStreamMgr()->stop(0);
            Z2GetSoundMgr()->startSound(bgmID, &seqMgr.mMainBgmHandle, NULL);
            seqMgr.mBgmStatus = 0xFF;
            return;
        case Z2BGM_LAKE:
            if (Z2GetLink() != NULL && Z2GetLink()->getCurrentPos() != NULL &&
                Z2GetLink()->getCurrentPos()->y > -10000.0f) {
                bgmID = Z2BGM_RAKKA_HOUSE;
            }
            break;
        case Z2BGM_VS_GANON_01:
            seqMgr.bgmAllUnMute(0);
            // fallthrough
        case Z2BGM_VS_GANON_02:
        case Z2BGM_VS_GANON_04:
        case Z2BGM_GOMA_BTL02:
            if (seqMgr.mStreamBgmHandle) {
                seqMgr.mStreamBgmHandle->stop(0);
            }
            seqMgr.mStreamBgmMaster.forceIn();
    }

    #if !PLATFORM_SHIELD
    if (Z2GetStatusMgr()->getDemoStatus() == 9) {
        if (seqMgr.mMainBgmHandle) {
            seqMgr.mMainBgmHandle->stop(0);
        }

        if (param_2 == 0) {
            if (seqMgr.mSubBgmHandle) {
                seqMgr.mSubBgmHandle->stop(0);
            }
            seqMgr.mMainBgmMaster.forceIn();
        }
    } else
    #endif
    {
        seqMgr.bgmStop(0, param_2);
    }

    if (bgmID == Z2BGM_FIELD_LINK_DAY || bgmID == Z2BGM_FIELD_LINK_NIGHT) {
        if (!registry->entryInterface[TRACK_HYRULE_FIELD_DAY].playOriginalTrack) {
            // play custom hyrule field day
        } else if (!registry->entryInterface[TRACK_HYRULE_FIELD_NIGHT].playOriginalTrack) {
            // play custom hyrule field night
        } else {
            seqMgr.fieldBgmStart();
        }
    } else {
        bool playOriginal = true;
        // Switch block to check custom tracks
        // Once playback logic is sorted, each case can be condensed to
        // a more generalized function, with track ID passed as a param
        // I also need a better way to check for day to night
        // (and vice versa) track transitions
        switch (bgmID) {
            case Z2BGM_CASTLE_TOWN:
                playOriginal = registry->entryInterface[TRACK_CASTLE_TOWN].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Castle Town
                }
                break;
            case Z2BGM_SUB_DUNGEON:
                playOriginal = registry->entryInterface[TRACK_CAVE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Cave
                }
                break;
            case Z2BGM_DEATH_MOUNTAIN01:
                playOriginal = registry->entryInterface[TRACK_DEATH_MOUNTAIN].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Death Mountain
                }
                break;
            case Z2BGM_FILONE_FOREST:
                playOriginal = registry->entryInterface[TRACK_FARON_WOODS].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Faron Woods
                }
                break;
            case Z2BGM_DESERT:
                playOriginal = registry->entryInterface[TRACK_GERUDO_DESERT].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Gerudo Desert
                }
                break;
            case Z2BGM_HIDDEN_VILLAGE:
                playOriginal = registry->entryInterface[TRACK_HIDDEN_VILLAGE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Hidden Village
                }
                break;
            case Z2BGM_INDOOR:
                playOriginal = registry->entryInterface[TRACK_INSIDE_A_HOUSE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Inside A House
                }
                break;
            case Z2BGM_DEATH_MOUNTAIN02:
                playOriginal = registry->entryInterface[TRACK_INSIDE_DEATH_MOUNTAIN].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Inside Death Mountain
                }
                break;
            // Kakariko Graveyard would likely be better handled in sceneBgmStart()
            case Z2BGM_KAKARIKO:
                playOriginal = registry->entryInterface[TRACK_KAKARIKO_VILLAGE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Kakariko Village
                }
                break;
            case Z2BGM_CHURCH2:
                playOriginal = registry->entryInterface[TRACK_KAKARIKO_SANCTUARY].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Kakariko Sanctuary
                }
                break;
            case Z2BGM_LAKE:
                playOriginal = registry->entryInterface[TRACK_LAKE_HYLIA].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Lake Hylia
                }
                break;
            case Z2BGM_HOLY_FOREST:
                playOriginal = registry->entryInterface[TRACK_LOST_WOODS].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Lost Woods
                }
                break;
            case Z2BGM_SHOP_MARO:
                playOriginal = registry->entryInterface[TRACK_MALO_MART].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Malo Mart
                }
                break;
            case Z2BGM_RANCH:
                playOriginal = registry->entryInterface[TRACK_ORDON_RANCH].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Ordon Ranch
                }
                break;
            case Z2BGM_TOAL_VILLEGE:
                playOriginal = registry->entryInterface[TRACK_ORDON_VILLAGE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Ordon Village
                }
                break;
            case Z2BGM_TWILIGHT:
                playOriginal = registry->entryInterface[TRACK_TWILIGHT].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Twilight
                }
                break;
            case Z2BGM_SHOP01:
                playOriginal = registry->entryInterface[TRACK_SHOP].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Shop
                }
                break;
            case Z2BGM_DUNGEON_FOREST:
                playOriginal = registry->entryInterface[TRACK_FOREST_TEMPLE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Forest Temple
                }
                break;
            case Z2BGM_DUNGEON_LV2:
                playOriginal = registry->entryInterface[TRACK_GORON_MINES].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Goron Mines
                }
                break;
            case Z2BGM_DUNGEON_LV3:
                playOriginal = registry->entryInterface[TRACK_LAKEBED_TEMPLE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Lakebed Temple
                }
                break;
            case Z2BGM_DUNGEON_LV4:
               playOriginal = registry->entryInterface[TRACK_ARBITERS_GROUNDS].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Arbiters Grounds
                }
                break;
            case Z2BGM_DUNGEON_LV5:
               playOriginal = registry->entryInterface[TRACK_SNOWPEAK_RUINS].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Snowpeak Ruins
                }
                break;
            case Z2BGM_DUNGEON_LV6:
               playOriginal = registry->entryInterface[TRACK_TEMPLE_OF_TIME].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Temple Of Time
                }
                break;
            case Z2BGM_DUNGEON_LV7:
               playOriginal = registry->entryInterface[TRACK_CITY_IN_THE_SKY].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom City In The Sky
                }
                break;
            case Z2BGM_DUNGEON_LV8:
               playOriginal = registry->entryInterface[TRACK_PALACE_OF_TWILIGHT].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Palace Of Twilight
                }
                break;
            case Z2BGM_DUNGEON_LV9_02:
               playOriginal = registry->entryInterface[TRACK_HYRULE_CASTLE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Hyrule Castle
                }
                break;
        }

        if (playOriginal) {
            Z2GetSoundMgr()->startSound(bgmID, &seqMgr.mMainBgmHandle, NULL);
            seqMgr.mBgmStatus = 0xFF;
        }
    }

    if (param_2 == 0 && fadeTime != 0) {
        seqMgr.mMainBgmMaster.fadeInFromOut(fadeTime);
    }

    if (bgmID == Z2BGM_BOSS_SNOWWOMAN_1 || bgmID == Z2BGM_HORSE_BATTLE
        || bgmID == Z2BGM_VS_GANON_02 || bgmID == Z2BGM_TOAL_VILLEGE)
    {
        seqMgr.changeBgmStatus(0);
    }

    if (seqMgr.mFlags.mTimeProcVolMod && !Z2GetStatusMgr()->checkDayTime()) {
        seqMgr.field_0xa4.forceOut();
    } else {
        seqMgr.field_0xa4.forceIn();
    }
}