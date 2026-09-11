#pragma once

#include "../context.hpp"
#include "../config/config.hpp"

class HookManager {
public:
    HookManager(MusicEntryRegistry& registry) : registry(&registry) {}

    ModResult addHooks();
    static void onBgmStartCallback(ModContext*, void* args, void* retval, void*);
    void onBgmStart(ModContext*, void* args, void* retval, void*);

private:
    MusicEntryRegistry* registry;
};