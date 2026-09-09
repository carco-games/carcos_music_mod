#pragma once

#include "../context.hpp"
#include "../config/config.hpp"

class HookManager {
public:
    HookManager(MusicEntryRegistry* registry) {
        // Pass the music registry class to the constructor in order to
        // access cvars in the hooks themselves
        this->registry = registry;
    }

    ModResult addHooks();
    static void onBgmStartCallback(ModContext*, void* args, void* retval, void*);
    void onBgmStart(ModContext*, void* args, void* retval, void*);

    MusicEntryRegistry* registry;
};