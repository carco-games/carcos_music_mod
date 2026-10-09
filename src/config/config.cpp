#include "config.hpp"
#include "mods/svc/log.hpp"
#include <cstdint>
#include <type_traits>

IMPORT_SERVICE(ConfigService, svc_config);

ConfigHandler* g_config;

#define CREATE_GLOBAL_CVARS(cvarName)                       \
    ConfigVarHandle g_cvar##cvarName##PlayOriginal;         \
    ConfigVarHandle g_cvar##cvarName##Filepath;             \
    ConfigVarHandle g_cvar##cvarName##Volume;               \
    ConfigVarHandle g_cvar##cvarName##LoopStartPosMs;       \
    ConfigVarHandle g_cvar##cvarName##FadeInDurationMs;     \
    ConfigVarHandle g_cvar##cvarName##FadeOutDurationMs;

GENERAL_AREAS(CREATE_GLOBAL_CVARS);
DUNGEONS(CREATE_GLOBAL_CVARS);
BOSSES(CREATE_GLOBAL_CVARS);

#define REGISTER_MUSIC_TRACK_CVARS(cvarName, name, trackID)                     \
    std::vector<ConfigVarHandle*> cvars = {&g_cvar##cvarName##PlayOriginal,     \
        &g_cvar##cvarName##Filepath, &g_cvar##cvarName##Volume,                 \
        &g_cvar##cvarName##LoopStartPosMs, &g_cvar##cvarName##FadeInDurationMs, \
        &g_cvar##cvarName##FadeOutDurationMs};                                  \
    registerMusicTrackCvars(#cvarName, name, cvars, trackID, error);

ModResult registerMusicTrackCvars(std::string baseName, std::string displayName, std::vector<ConfigVarHandle*> cvars, int64_t trackID, ModError* error) {
    ModResult result;
    std::string playOriginalName = baseName + "PlayOriginal";
    result = ConfigHandler::register_cvar<bool>(playOriginalName.c_str(), true, *cvars[0], error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register PlayOriginal");
    }

    std::string filepathName = baseName + "Filepath";
    result = ConfigHandler::register_cvar<std::string>(filepathName.c_str(), "", *cvars[1], error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register Filepath");
    }

    std::string volumeName = baseName + "Volume";
    result = ConfigHandler::register_cvar<float>(volumeName.c_str(), 1.0f, *cvars[2], error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register Volume");
    }

    std::string loopStartPosMsName = baseName + "LoopStartPosMs";
    result = ConfigHandler::register_cvar<int64_t>(loopStartPosMsName.c_str(), 0, *cvars[3], error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register LoopStartPosMs");
    }

    std::string fadeInDurationMs = baseName + "FadeInDurationMs";
    result = ConfigHandler::register_cvar<int64_t>(fadeInDurationMs.c_str(), 0, *cvars[4], error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register FadeInDurationMs");
    }

    std::string fadeOutDurationMs = baseName + "FadeOutDurationMs";
    result = ConfigHandler::register_cvar<int64_t>(fadeOutDurationMs.c_str(), 0, *cvars[5], error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register FadeOutDurationMs");
    }
}

ModResult ConfigHandler::initialize(ModError* error) {
    g_config = this;
    ModResult result;

    GENERAL_AREAS(REGISTER_MUSIC_TRACK_CVARS);
    DUNGEONS(REGISTER_MUSIC_TRACK_CVARS);
    BOSSES(REGISTER_MUSIC_TRACK_CVARS);

    mapCvarsToHandler();

    return result;
}

#define MAP_GENERAL_AREA_CVARS(cvarName, displayName, trackID)                          \
    generalAreaCvars.cvarName.name = displayName;                                       \
    generalAreaCvars.cvarName.PlayOriginal = &g_cvar##cvarName##PlayOriginal;           \
    generalAreaCvars.cvarName.Filepath = &g_cvar##cvarName##Filepath;                   \
    generalAreaCvars.cvarName.Volume = &g_cvar##cvarName##Volume;                       \
    generalAreaCvars.cvarName.LoopStartPosMs = &g_cvar##cvarName##LoopStartPosMs;       \
    generalAreaCvars.cvarName.FadeInDurationMs = &g_cvar##cvarName##FadeInDurationMs;   \
    generalAreaCvars.cvarName.FadeOutDurationMs = &g_cvar##cvarName##FadeOutDurationMs;

#define MAP_DUNGEON_CVARS(cvarName, displayName, trackID)                               \
    dungeonCvars.cvarName.name = displayName;                                           \
    dungeonCvars.cvarName.PlayOriginal = &g_cvar##cvarName##PlayOriginal;               \
    dungeonCvars.cvarName.Filepath = &g_cvar##cvarName##Filepath;                       \
    dungeonCvars.cvarName.Volume = &g_cvar##cvarName##Volume;                           \
    dungeonCvars.cvarName.LoopStartPosMs = &g_cvar##cvarName##LoopStartPosMs;           \
    dungeonCvars.cvarName.FadeInDurationMs = &g_cvar##cvarName##FadeInDurationMs;       \
    dungeonCvars.cvarName.FadeOutDurationMs = &g_cvar##cvarName##FadeOutDurationMs;

#define MAP_BOSS_CVARS(cvarName, displayName, trackID)                              \
    bossCvars.cvarName.name = displayName;                                          \
    bossCvars.cvarName.PlayOriginal = &g_cvar##cvarName##PlayOriginal;              \
    bossCvars.cvarName.Filepath = &g_cvar##cvarName##Filepath;                      \
    bossCvars.cvarName.Volume = &g_cvar##cvarName##Volume;                          \
    bossCvars.cvarName.LoopStartPosMs = &g_cvar##cvarName##LoopStartPosMs;          \
    bossCvars.cvarName.FadeInDurationMs = &g_cvar##cvarName##FadeInDurationMs;      \
    bossCvars.cvarName.FadeOutDurationMs = &g_cvar##cvarName##FadeOutDurationMs;

void ConfigHandler::mapCvarsToHandler() {
    GENERAL_AREAS(MAP_GENERAL_AREA_CVARS);
    DUNGEONS(MAP_DUNGEON_CVARS);
    BOSSES(MAP_BOSS_CVARS);
    bossCvars.setIsBossTrack();
}