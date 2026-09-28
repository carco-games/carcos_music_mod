#pragma once

#include "../context.hpp"
#include "../config/config.hpp"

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

class HookManager {
public:
    enum MainBgm {
        /* 0x0 */ BGM_HYRULE_FIELD,
        /* 0x1 */ BGM_ORDON_VILLAGE,
        /* 0x2 */ BGM_
    };

    HookManager(MusicEntryRegistry& registry) : registry(&registry) {}
    ModResult initialize(ModError* error);

    MusicEntryRegistry* getMusicEntryRegistry() { return registry; }
    bool getIsCustomMusicPlaying() { return isCustomMusicPlaying; }
    void setCustomMusicPlaying(bool value) { isCustomMusicPlaying = value; }
    ConfigHandler* getConfigHandler() { return configHandler; }
private:
    ConfigHandler* configHandler;
    bool isCustomMusicPlaying;

};