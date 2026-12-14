#include "config.hpp"
#include "hooks/hooks.hpp"
#include "Z2DxStreamMgr.hpp"
#include "ui/music_player.hpp"
#include "ui/ui.hpp"
#include "defaults/carco_defaults.hpp"

DEFINE_MOD();

IMPORT_SERVICE(LogService, svc_log);

// Globals
UiHandler g_uiHandler;
HooksManager g_hooksManager;

extern "C" {
MOD_EXPORT ModResult mod_initialize(ModError* error) {
    svc_log->info(mod_ctx, "music mod initialized");

    ModResult result = Z2DxGetConfig().registerCvars(error);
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

MOD_EXPORT ModResult mod_update(ModError*) {
    Z2DxGetStreamMgr().update();
    updateMusicPlayer();

    // Handle Carco Defaults
    Z2DxCarcoDefaultsCallback();

    return MOD_OK;
}

MOD_EXPORT ModResult mod_shutdown(ModError*) {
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

    // g_audioHandler.resumeOriginalMusic();

    return MOD_OK;
}
}
