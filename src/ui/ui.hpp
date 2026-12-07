#pragma once

#include <mods/svc/ui.hpp>

void openMusicPlayer(ModContext*, void* user_data);

class UiHandler {
public:
    ModResult initialize();
    ModResult addControl(UiElementHandle pane, const UiControlDesc& desc);
private:
};