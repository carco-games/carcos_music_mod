#pragma once

#include "../context.hpp"
#include "../config/config.hpp"
#include <mods/svc/ui.hpp>

class UiHandler {
public:
    UiHandler(MusicEntryRegistry registry);
    void initialize();
    void addControl(UiElementHandle pane, const UiControlDesc& desc);

    ModResult buildInitialPanel(ModContext*, UiElementHandle panel, void*, ModError*);
    void onOpenMainMenu();
    ModResult buildAreasTab(ModContext* mod_ctx, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error);
};