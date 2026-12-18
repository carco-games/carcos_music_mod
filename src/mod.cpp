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

    check(Z2DxGetConfig().registerCvars(error), "Registering Cvars");

    check(g_uiHandler.initialize(), "Initializing UI");

    check(g_hooksManager.initialize(error), "Initializing Hooks");

    return MOD_OK;
}

MOD_EXPORT ModResult mod_update(ModError*) {
    Z2DxGetStreamMgr().update();
    updateMusicPlayer();

    // Handle Carco Defaults
    Z2DxCarcoDefaultsCallback();

    return MOD_OK;
}

MOD_EXPORT ModResult mod_shutdown(ModError*) {
    Z2DxShutdownCarcoDefaults();
    Z2DxGetStreamMgr().shutdown();

    return MOD_OK;
}
}
