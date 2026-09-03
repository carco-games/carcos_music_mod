#include "context.hpp"
#include "config/config.hpp"
#include "mods/hook.hpp"
#include "mods/svc/hook.h"

DEFINE_MOD();

IMPORT_SERVICE(LogService, svc_log);
IMPORT_SERVICE(HookService, svc_hook);

extern "C" {
MOD_EXPORT ModResult mod_initialize(ModError* error) {
    svc_log->info(mod_ctx, "music mod initialized");

    MusicEntryRegistry registry;
    registry.registerMusicEntries(error);
    svc_log->info(mod_ctx, "music entries registered");

    return MOD_OK;
}

MOD_EXPORT ModResult mod_update(ModError* error) {
    return MOD_OK;
}

MOD_EXPORT ModResult mod_shutdown(ModError* error) {
    return MOD_OK;
}
}
