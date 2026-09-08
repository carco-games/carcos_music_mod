#pragma once

#include "../context.hpp"
#include "../config/config.hpp"
#include "mods/svc/ui.h"

class UiHandler {
public:
    UiHandler(MusicEntryRegistry* registry);
    void initialize();
    void addControl(UiElementHandle pane, const UiControlDesc& desc);

    static ModResult buildInitialPanelCallback(ModContext*, UiElementHandle panel, void*, ModError*);
    ModResult buildInitialPanel(ModContext*, UiElementHandle panel, void*, ModError*);
    static void onOpenMainMenuCallback(ModContext*, void*);
    void onOpenMainMenu();
    static ModResult buildAreasTabCallback(ModContext*, UiWindowHandle, UiElementHandle left,
                                           UiElementHandle right, void*, ModError*);
    ModResult buildAreasTab(ModContext*, UiWindowHandle, UiElementHandle left,
                            UiElementHandle right, void*, ModError*);

};