#include "hooks.hpp"
#include <Z2SceneMgr.h>
#include <Z2SoundMgr.h>
#include <Z2LinkMgr.h>

ModResult HookManager::addHooks() {
    if (mods::hook::replace<BgmStart>(onBgmStart) != MOD_OK) {

    }
}

void HookManager::onBgmStart(ModContext*, void* args, void* retval, void*) {
    // Get param references
    Z2SeqMgr& seqMgr = mods::arg_ref<Z2SeqMgr>(args, 0);
    u32 bgmID = mods::arg<u32>(args, 1);
    s32& param_2 = mods::arg_ref<s32>(args, 3);

    DUSK_AUDIO_SKIP();

    switch(bgmID) {
        case 0xFFFFFFFF:
            return;
        case 0x200005D:
            bgmAllUnMute(33);
            bgmStreamPrepare(0x200005d);
            bgmStreamPlay();
            return;
        case Z2BGM_BOSSBABA_1:
            if (registry.entryInterface[TRCK_DIABABA_PHASE_1].playOriginalTrack) {
                param_2 = 1;
                seqMgr.mMainBgmMaster.forceIn();
            } else {
                // Play Diababa Phase 1
            }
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
            if (registry.entryInterface[TRCK_LAKE_HYLIA].playOriginalTrack) {
                if (Z2GetLink() != NULL && Z2GetLink()->getCurrentPos() != NULL &&
                    Z2GetLink()->getCurrentPos()->y > -10000.0f) {
                    bgmID = Z2BGM_RAKKA_HOUSE;
                }
            }
            break;
    }
}