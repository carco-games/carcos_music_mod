#pragma once

#include "../context.hpp"
#include "../config/config.hpp"
#include "mods/hook.hpp"
#include "Z2AudioLib/Z2SeqMgr.h"

DEFINE_HOOK(&Z2SeqMgr::bgmStart, BgmStart);

class HookManager {
public:
    HookManager(MusicEntryRegistry* registry) {
        // Pass the music registry class to the constructor in order to
        // access cvars in the hooks themselves
        this->registry = registry;
    }

    ModResult addHooks();
    void onBgmStart(ModContext*, void* args, void* retval, void*);

    MusicEntryRegistry* registry;
};