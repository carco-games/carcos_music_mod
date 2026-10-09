#pragma once

#include "../context.hpp"
#include "../config/config.hpp"
#include "../audio/audio_handler.hpp"
#include <mods/svc/ui.hpp>

class UiHandler {
public:
    ModResult initialize(ConfigHandler* config_handler, AudioHandler* audio_handler);
    ModResult addControl(UiElementHandle pane, const UiControlDesc& desc);
    ConfigHandler* getConfigHandler() { return configHandler; }
    AudioHandler* getAudioHandler() { return audioHandler; }
private:
    ConfigHandler* configHandler;
    AudioHandler* audioHandler;
};