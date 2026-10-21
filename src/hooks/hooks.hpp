#pragma once

#include "../context.hpp"
#include "../audio/audio_handler.hpp"

#define POST_HOOK(entry, function, error_msg)               \
    result = mods::hook::add_post<entry>(function);         \
    if (result != MOD_OK) {                                 \
        return mods::set_error(error, result, error_msg);   \
    }

#define PRE_HOOK(entry, function, error_msg)                \
    result = mods::hook::add_pre<entry>(function);          \
    if (result != MOD_OK) {                                 \
        return mods::set_error(error, result, error_msg);   \
    }

#define REPLACE_HOOK(entry, function, error_msg)            \
    result = mods::hook::replace<entry>(function);          \
    if (result != MOD_OK) {                                 \
        return mods::set_error(error, result, error_msg);   \
    }

class HooksManager {
public:
    ModResult initialize(ConfigHandler* config_handler, AudioHandler* audio_handler, ModError* error);
    ConfigHandler* getConfigHandler() { return configHandler; }
    AudioHandler* getAudioHandler() { return audioHandler; }

private:
    ConfigHandler* configHandler;
    AudioHandler* audioHandler;
};