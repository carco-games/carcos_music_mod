#include "context.hpp"
#include "config/config.hpp"
#include "hooks/hooks.hpp"
#include "ui/ui.hpp"
#include "mods/hook.hpp"
#include "mods/svc/hook.h"

DEFINE_MOD();

IMPORT_SERVICE(HookService, svc_hook);

extern "C" {
MOD_EXPORT ModResult mod_initialize(ModError* error) {
    svc_log->info(mod_ctx, "music mod initialized");

    MusicEntryRegistry registry;
    registry.registerMusicEntries(error);
    svc_log->info(mod_ctx, "music entries registered");
    registry.mapNextTracks();
    svc_log->info(mod_ctx, "entry nextTracks mapped");

    HookManager* hookManager = new HookManager(&registry);

    UiHandler* uiHandler = new UiHandler(&registry);
    uiHandler->initialize();

    return MOD_OK;
}

MOD_EXPORT ModResult mod_update(ModError* error) {
    return MOD_OK;
}

MOD_EXPORT ModResult mod_shutdown(ModError* error) {
    return MOD_OK;
}
}
