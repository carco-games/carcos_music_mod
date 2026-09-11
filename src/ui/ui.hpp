#pragma once

#include "../context.hpp"
#include "../config/config.hpp"
#include <mods/svc/ui.hpp>

class UiHandler {
public:
    UiHandler(MusicEntryRegistry& registry) : registry(&registry) {}
    ModResult initialize();
    ModResult addControl(UiElementHandle pane, const UiControlDesc& desc);
    ModResult buildInitialPanel(ModContext*, UiElementHandle panel, void*, ModError*);
    void onOpenMainMenu();
    void onOpenMusicPlayer();
    ModResult addBossSection(UiElementHandle group_pane, UiElementHandle options_pane, size_t initial_idx,
                             size_t num_of_phases, ModError* error);
    ModResult buildAreasTab(ModContext*, UiWindowHandle, UiElementHandle, UiElementHandle, void*, ModError*);
    ModResult buildDungeonsTab(ModContext*, UiWindowHandle, UiElementHandle, UiElementHandle, void*, ModError*);
    ModResult buildBossesTab(ModContext*, UiWindowHandle, UiElementHandle, UiElementHandle, void*, ModError*);
    ModResult buildCutscenesTab(ModContext*, UiWindowHandle, UiElementHandle, UiElementHandle, void*, ModError*);
    ModResult buildMiscTab(ModContext*, UiWindowHandle, UiElementHandle, UiElementHandle, void*, ModError*);

private:
    MusicEntryRegistry* registry;
};