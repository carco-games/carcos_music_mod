#include "hooks.hpp"
#include <Z2SceneMgr.h>
#include <Z2SoundMgr.h>
#include <Z2LinkMgr.h>
#include <Z2StatusMgr.h>

ModResult HookManager::addHooks() {
    if (mods::hook::replace<BgmStart>(onBgmStart) != MOD_OK) {

    }
}

void HookManager::onBgmStart(ModContext*, void* args, void* retval, void*) {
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
        if (!registry.entryInterface[TRCK_HYRULE_FIELD_DAY].playOriginalTrack) {
            // play custom hyrule field day
        } else if (!registry.entryInterface[TRCK_HYRULE_FIELD_NIGHT].playOriginalTrack) {
            // play custom hyrule field night
        } else {
            seqMgr.fieldBgmStart();
        }
    } else {
        bool playOriginal = true;
        // Switch block to check custom tracks
        switch (bgmID) {
            case Z2BGM_CASTLE_TOWN:
                playOriginal = registry.entryInterface[TRCK_CASTLE_TOWN].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Castle Town
                }
                break;
            case Z2BGM_SUB_DUNGEON:
                playOriginal = registry.entryInterface[TRCK_CAVE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Cave
                }
                break;
            case Z2BGM_DEATH_MOUNTAIN01:
                playOriginal = registry.entryInterface[TRCK_DEATH_MOUNTAIN].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Death Mountain
                }
                break;
            case Z2BGM_FILONE_FOREST:
                playOriginal = registry.entryInterface[TRCK_FARON_WOODS].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Faron Woods
                }
                break;
            case Z2BGM_DESERT:
                playOriginal = registry.entryInterface[TRCK_GERUDO_DESERT].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Gerudo Desert
                }
                break;
            case Z2BGM_HIDDEN_VILLAGE:
                playOriginal = registry.entryInterface[TRCK_HIDDEN_VILLAGE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Hidden Village
                }
                break;
            case Z2BGM_INDOOR:
                playOriginal = registry.entryInterface[TRCK_INSIDE_A_HOUSE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Inside A House
                }
                break;
            case Z2BGM_DEATH_MOUNTAIN02:
                playOriginal = registry.entryInterface[TRCK_INSIDE_DEATH_MOUNTAIN].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Inside Death Mountain
                }
                break;
            // Kakariko Graveyard would likely be better handled in sceneBgmStart()
            case Z2BGM_KAKARIKO:
                playOriginal = registry.entryInterface[TRCK_KAKARIKO_VILLAGE].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Kakariko Village
                }
                break;
            case Z2BGM_CHURCH2:
                playOriginal = registry.entryInterface[TRCK_KAKARIKO_SANCTUARY].playOriginalTrack;
                if (!playOriginal) {
                    // Play custom Kakariko Sanctuary
                }
                break;
            case 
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