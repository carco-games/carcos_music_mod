#include "context.hpp"
#include "config/config.hpp"
#include "ui/ui.hpp"
#include "hooks/hooks.hpp"
#include "audio/audio_handler.hpp"

DEFINE_MOD();

IMPORT_SERVICE(LogService, svc_log);

// Globals
ConfigHandler g_configHandler;
UiHandler g_uiHandler;
HooksManager g_hooksManager;
AudioHandler g_audioHandler;

extern "C" {
MOD_EXPORT ModResult mod_initialize(ModError* error) {
    ModResult result;
    svc_log->info(mod_ctx, "music mod initialized");

    result = g_configHandler.initialize(error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to initialize config");
    }

    g_audioHandler.initialize(&g_configHandler);

    result = g_uiHandler.initialize(&g_configHandler, &g_audioHandler);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to initialize ui");
    }

    result = g_hooksManager.initialize(&g_configHandler, &g_audioHandler, error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to initialize hooks");
    }

    return result;
}

MOD_EXPORT ModResult mod_update(ModError* error) {
    g_audioHandler.update(error);
    return MOD_OK;
}

MOD_EXPORT ModResult mod_shutdown(ModError* error) {
    // while (g_audioHandler.getPrimaryStreamPlaying()) {
    //     if (!g_audioHandler.getPrimaryStreamFadeOut()) {
    //         g_audioHandler.fadeOutPrimary(2000, 0.0f);
    //     }
    // }

    // while (g_audioHandler.getSecondaryStreamPlaying()) {
    //     if (!g_audioHandler.getSecondaryStreamFadeOut()) {
    //         g_audioHandler.fadeOutSecondary(2000, 0.0f);
    //     }
    // }

    g_audioHandler.resumeOriginalMusic();

    return MOD_OK;
}
}
