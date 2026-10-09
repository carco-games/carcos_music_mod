#pragma once

#include "../context.hpp"
#include "../config/config.hpp"
#include <mods/svc/ui.hpp>

class UiHandler {
public:
    ModResult initialize();
    ModResult addControl(UiElementHandle pane, const UiControlDesc& desc);
    ConfigHandler* getConfigHandler() { return configHandler; }
private:
    ConfigHandler* configHandler;
};