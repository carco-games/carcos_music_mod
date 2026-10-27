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
    cvars = {&g_cvar##cvarName##PlayOriginal,                                   \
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
    result = ConfigHandler::register_cvar<int64_t>(volumeName.c_str(), 70, *cvars[2], error);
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

ConfigVarHandle g_carcoDefaultsFolderPath;

ModResult ConfigHandler::initialize(ModError* error) {
    g_config = this;
    ModResult result;
    std::vector<ConfigVarHandle*> cvars;

    GENERAL_AREAS(REGISTER_MUSIC_TRACK_CVARS);
    DUNGEONS(REGISTER_MUSIC_TRACK_CVARS);
    BOSSES(REGISTER_MUSIC_TRACK_CVARS);

    result = ConfigHandler::register_cvar<std::string>("carcoDefaultsFolderPath", "", g_carcoDefaultsFolderPath, error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register carcoDefaultsFolderPath");
    }

    mapCvarsToHandler();

    return result;
}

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

void ConfigHandler::mapCvarsToHandler() {
    GENERAL_AREAS(MAP_GENERAL_AREA_CVARS);
    DUNGEONS(MAP_DUNGEON_CVARS);
    BOSSES(MAP_BOSS_CVARS);
    bossMusic.setIsBossTrack();
    for (int64_t i = 0; i < GA_COUNT; i++) {
        generalAreaMusic.getTracks()[i]->trackID = i;
        generalAreaMusic.getTracks()[i]->trackType = 0;
    }
    for (int64_t i = 0; i < DUNG_COUNT; i++) {
        dungeonMusic.getTracks()[i]->trackID = i;
        dungeonMusic.getTracks()[i]->trackType = 1;
    }
    for (int64_t i = 0; i < BOSS_COUNT; i++) {
        bossMusic.getTracks()[i]->trackID = i;
        bossMusic.getTracks()[i]->trackType = 2;
    }
    carcoDefaultsFolderPath = g_carcoDefaultsFolderPath;
}