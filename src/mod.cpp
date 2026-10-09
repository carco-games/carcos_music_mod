#include "context.hpp"
#include "config/config.hpp"
#include "ui/ui.hpp"
#include "hooks/hooks.hpp"

DEFINE_MOD();

IMPORT_SERVICE(LogService, svc_log);

// Globals
ConfigHandler g_configHandler;
UiHandler g_uiHandler;
HooksManager g_hooksManager;

extern "C" {
MOD_EXPORT ModResult mod_initialize(ModError* error) {
    ModResult result;
    svc_log->info(mod_ctx, "music mod initialized");

    result = g_configHandler.initialize(error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to initialize config");
    }

    result = g_uiHandler.initialize();
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to initialize ui");
    }

    result = g_hooksManager.initialize(error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to initialize hooks");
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
