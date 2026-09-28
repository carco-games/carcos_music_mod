#include "context.hpp"
#include "config/config.hpp"
#include "hooks/hooks.hpp"
#include "ui/ui.hpp"
#include "mods/hook.hpp"
#include "mods/svc/hook.h"
#include "mods/svc/log.hpp"

DEFINE_MOD();

IMPORT_SERVICE(LogService, svc_log);

// Globals
static MusicEntryRegistry g_registry;
static UiHandler g_uiHandler(g_registry);
static HookManager g_hookManager(g_registry);

extern "C" {
MOD_EXPORT ModResult mod_initialize(ModError* error) {
    ModResult result;
    svc_log->info(mod_ctx, "music mod initialized");

    result = g_registry.registerMusicEntries(error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to set all music entries");
    }
    g_registry.mapNextTracks();
    svc_log->info(mod_ctx, "entry nextTracks mapped");

    result = g_uiHandler.initialize();
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to initialize ui");
    }

    result = g_hookManager.addHooks(error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to add hooks");
    }

    return result;
}

MOD_EXPORT ModResult mod_update(ModError* error) {
    return MOD_OK;
}

MOD_EXPORT ModResult mod_shutdown(ModError* error) {
    return MOD_OK;
}
}
