#pragma once

#include "../context.hpp"
#include "../config/config.hpp"
#include <mods/svc/ui.hpp>

class UiHandler {
public:
    UiHandler(ConfigHandler& registry) : registry(&registry) {}
    ModResult initialize();
    ModResult addControl(UiElementHandle pane, const UiControlDesc& desc);
    void onOpenMusicPlayer();
    ModResult addBossSection(UiElementHandle group_pane, UiElementHandle options_pane, size_t initial_idx,
                             size_t num_of_phases, ModError* error);
    ModResult buildDungeonsTab(ModContext*, UiWindowHandle, UiElementHandle, UiElementHandle, void*, ModError*);
    ModResult buildBossesTab(ModContext*, UiWindowHandle, UiElementHandle, UiElementHandle, void*, ModError*);
    ModResult buildCutscenesTab(ModContext*, UiWindowHandle, UiElementHandle, UiElementHandle, void*, ModError*);
    ModResult buildMiscTab(ModContext*, UiWindowHandle, UiElementHandle, UiElementHandle, void*, ModError*);
    ConfigHandler* getConfigHandler() { return configHandler; }

private:
    ConfigHandler* configHandler;
};