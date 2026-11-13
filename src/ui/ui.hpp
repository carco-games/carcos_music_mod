#pragma once

#include <mods/svc/ui.hpp>

class ConfigHandler;
class AudioHandler;

void openMusicPlayer(ModContext*, void* user_data);
AudioHandler* getAudio();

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