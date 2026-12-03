// #include "config.hpp"
#include "../include/config/config.hpp"
#include "mods/svc/log.hpp"
#include <cstdint>
#include <type_traits>

IMPORT_SERVICE(ConfigService, svc_config);

Config* g_config;

#define CREATE_GLOBAL_CVARS(cvarName)                       \
    ConfigVarHandle g_cvar##cvarName##PlayOriginal;         \
    ConfigVarHandle g_cvar##cvarName##Filepath;             \
    ConfigVarHandle g_cvar##cvarName##Volume;               \
    ConfigVarHandle g_cvar##cvarName##LoopStartPosMs;       \
    ConfigVarHandle g_cvar##cvarName##FadeInDurationMs;     \
    ConfigVarHandle g_cvar##cvarName##FadeOutDurationMs;

// GENERAL_AREAS(CREATE_GLOBAL_CVARS);
// DUNGEONS(CREATE_GLOBAL_CVARS);
// BOSSES(CREATE_GLOBAL_CVARS);

#define REGISTER_MUSIC_TRACK_CVARS(cvarName, name, trackID)                     \
    cvars = {&g_cvar##cvarName##PlayOriginal,                                   \
        &g_cvar##cvarName##Filepath, &g_cvar##cvarName##Volume,                 \
        &g_cvar##cvarName##LoopStartPosMs, &g_cvar##cvarName##FadeInDurationMs, \
        &g_cvar##cvarName##FadeOutDurationMs};                                  \
    registerMusicTrackCvars(#cvarName, name, cvars, trackID, error);

template <typename T>
static ModResult register_cvar(const char* name, T defaultValue, ConfigVarHandle& handle, ModError* error) {
    ConfigVarDesc cvarDesc = CONFIG_VAR_DESC_INIT;
    cvarDesc.name = name;
    if constexpr (std::is_same_v<T, bool>) {
        cvarDesc.type = CONFIG_VAR_BOOL;
        cvarDesc.default_bool = defaultValue;
    } else if constexpr (std::is_same_v<T, int64_t>) {
        cvarDesc.type = CONFIG_VAR_INT;
        cvarDesc.default_int = defaultValue;
    } else if constexpr (std::is_same_v<T, std::string>) {
        cvarDesc.type = CONFIG_VAR_STRING;
        cvarDesc.default_string = defaultValue.c_str();
    } else if constexpr (std::is_same_v<T, float>) {
        cvarDesc.type = CONFIG_VAR_FLOAT;
        cvarDesc.default_float = defaultValue;
    }

    if (svc_config->register_var(mod_ctx, &cvarDesc, &handle) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to register cvar option");
    }
    return MOD_OK;
}

std::string constructCvarName(const std::string& name, std::string suffix) {
    std::string result;

    for (char c : name) {
        if (c != ' ' && c != '-') {
            result += c;
        }
    }

    result += suffix;
    return result;
}

ModResult Config::registerCvars(ModError* error) {
    ModResult result;
    for (auto& group : configGroups) {
        for (auto& trackConfig : group->getTrackConfigs()) {
            std::string name = trackConfig.getName();
            std::string cvarName = constructCvarName(name, "PlayOriginal");
            result = register_cvar<bool>(cvarName.c_str(), true, trackConfig.getPlayOriginal().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register PlayOriginal");
            }

            cvarName = constructCvarName(name, "Filepath");
            result = register_cvar<std::string>(cvarName.c_str(), "", trackConfig.getFilepath().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register Filepath");
            }

            cvarName = constructCvarName(name, "Volume");
            result = register_cvar<int64_t>(cvarName.c_str(), 70, trackConfig.getVolume().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register Volume");
            }

            cvarName = constructCvarName(name, "LoopStartPosMs");
            result = register_cvar<int64_t>(cvarName.c_str(), 0, trackConfig.getLoopStartPosMs().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register LoopStartPosMs");
            }

            cvarName = constructCvarName(name, "FadeInDurationMs");
            result = register_cvar<int64_t>(cvarName.c_str(), 0, trackConfig.getFadeInDurationMs().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register FadeInDurationMs");
            }

            cvarName = constructCvarName(name, "FadeOutDurationMs");
            result = register_cvar<int64_t>(cvarName.c_str(), 0, trackConfig.getFadeOutDurationMs().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register FadeOutDurationMs");
            }
        }
    }

    result = register_cvar<std::string>("baseTracksFolderPath", "", baseTracksFolderPath, error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register baseTracksFolderPath");
    }

    return result;
}

// ModResult registerMusicTrackCvars(std::string baseName, std::string displayName, std::vector<ConfigVarHandle*> cvars, int64_t trackID, ModError* error) {
//     ModResult result;
// }

// ConfigVarHandle g_baseTracksFolderPath;

// ModResult Config::initialize(ModError* error) {
//     // g_config = this;

//     // GENERAL_AREAS(REGISTER_MUSIC_TRACK_CVARS);
//     // DUNGEONS(REGISTER_MUSIC_TRACK_CVARS);
//     // BOSSES(REGISTER_MUSIC_TRACK_CVARS);
//     return registerCvars(error);

//     // result = register_cvar<std::string>("baseTracksFolderPath", "", g_baseTracksFolderPath, error);
//     // if (result != MOD_OK) {
//     //     return mods::set_error(error, result, "Failed to register baseTracksFolderPath");
//     // }

//     // mapCvarsToHandler();
// }

#define MAP_GENERAL_AREA_CVARS(cvarName, displayName, trackID)                          \
    generalAreaMusic.cvarName.name = displayName;                                       \
    generalAreaMusic.cvarName.PlayOriginal = &g_cvar##cvarName##PlayOriginal;           \
    generalAreaMusic.cvarName.Filepath = &g_cvar##cvarName##Filepath;                   \
    generalAreaMusic.cvarName.Volume = &g_cvar##cvarName##Volume;                       \
    generalAreaMusic.cvarName.LoopStartPosMs = &g_cvar##cvarName##LoopStartPosMs;       \
    generalAreaMusic.cvarName.FadeInDurationMs = &g_cvar##cvarName##FadeInDurationMs;   \
    generalAreaMusic.cvarName.FadeOutDurationMs = &g_cvar##cvarName##FadeOutDurationMs;

#define MAP_DUNGEON_CVARS(cvarName, displayName, trackID)                               \
    dungeonMusic.cvarName.name = displayName;                                           \
    dungeonMusic.cvarName.PlayOriginal = &g_cvar##cvarName##PlayOriginal;               \
    dungeonMusic.cvarName.Filepath = &g_cvar##cvarName##Filepath;                       \
    dungeonMusic.cvarName.Volume = &g_cvar##cvarName##Volume;                           \
    dungeonMusic.cvarName.LoopStartPosMs = &g_cvar##cvarName##LoopStartPosMs;           \
    dungeonMusic.cvarName.FadeInDurationMs = &g_cvar##cvarName##FadeInDurationMs;       \
    dungeonMusic.cvarName.FadeOutDurationMs = &g_cvar##cvarName##FadeOutDurationMs;

#define MAP_BOSS_CVARS(cvarName, displayName, trackID)                              \
    bossMusic.cvarName.name = displayName;                                          \
    bossMusic.cvarName.PlayOriginal = &g_cvar##cvarName##PlayOriginal;              \
    bossMusic.cvarName.Filepath = &g_cvar##cvarName##Filepath;                      \
    bossMusic.cvarName.Volume = &g_cvar##cvarName##Volume;                          \
    bossMusic.cvarName.LoopStartPosMs = &g_cvar##cvarName##LoopStartPosMs;          \
    bossMusic.cvarName.FadeInDurationMs = &g_cvar##cvarName##FadeInDurationMs;      \
    bossMusic.cvarName.FadeOutDurationMs = &g_cvar##cvarName##FadeOutDurationMs;

// void ConfigHandler::mapCvarsToHandler() {
//     GENERAL_AREAS(MAP_GENERAL_AREA_CVARS);
//     DUNGEONS(MAP_DUNGEON_CVARS);
//     BOSSES(MAP_BOSS_CVARS);
//     bossMusic.setIsBossTrack();
//     for (int64_t i = 0; i < GA_COUNT; i++) {
//         generalAreaMusic.getTracks()[i]->trackID = i;
//         generalAreaMusic.getTracks()[i]->trackType = 0;
//     }
//     for (int64_t i = 0; i < DUNG_COUNT; i++) {
//         dungeonMusic.getTracks()[i]->trackID = i;
//         dungeonMusic.getTracks()[i]->trackType = 1;
//     }
//     for (int64_t i = 0; i < BOSS_COUNT; i++) {
//         bossMusic.getTracks()[i]->trackID = i;
//         bossMusic.getTracks()[i]->trackType = 2;
//     }
//     baseTracksFolderPath = g_baseTracksFolderPath;
// }