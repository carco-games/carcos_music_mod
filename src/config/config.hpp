#pragma once

#include <mods/svc/config.h>
#include "../context.hpp"
#include <variant>

struct Track {
    std::string name;
    bool isBossTrack;
    ConfigVarHandle* PlayOriginal;
    ConfigVarHandle* Filepath;
    ConfigVarHandle* Volume;
    ConfigVarHandle* LoopStartPosMs;
    ConfigVarHandle* FadeInDurationMs;
    ConfigVarHandle* FadeOutDurationMs;
};

#define GET_TRACK(name) \
    &name,

#define CREATE_TRACK(cvarName, trackName)   \
    Track cvarName{trackName};

#define TRACK_CVARS(X)                  \
    X(PlayOriginal, bool, false)        \
    X(Filepath, std::string, "")        \
    X(Volume, float, 1.0f)              \
    X(LoopStartPosMs, int64_t, 0)       \
    X(FadeInDurationMs, int64_t, 0)     \
    X(FadeOutDurationMs, int64_t, 0)    \

#define DEFINE_AREA_GETTERS(cvar, type, default)                                        \
    ConfigVarHandle getGeneralAreaCvar##cvar(int64_t trackID) {                         \
        return *generalAreaMusic.getTracks()[trackID]->cvar;                             \
    }                                                                                   \
    type getGeneralArea##cvar(int64_t trackID) {                                        \
        return getOption<type>(*generalAreaMusic.getTracks()[trackID]->cvar, default);   \
    }

#define DEFINE_DUNGEON_GETTERS(cvar, type, default)                                 \
    ConfigVarHandle getDungeonCvar##cvar(int64_t trackID) {                         \
        return *dungeonMusic.getTracks()[trackID]->cvar;                             \
    }                                                                               \
    type getDungeon##cvar(int64_t trackID) {                                        \
        return getOption<type>(*dungeonMusic.getTracks()[trackID]->cvar, default);   \
    }

#define DEFINE_BOSS_GETTERS(cvar, type, default)                                \
    ConfigVarHandle getBossCvar##cvar(int64_t trackID) {                        \
        return *bossMusic.getTracks()[trackID]->cvar;                            \
    }                                                                           \
    type getBoss##cvar(int64_t trackID) {                                       \
        return getOption<type>(*bossMusic.getTracks()[trackID]->cvar, default);  \
    }

class ConfigHandler {
public:
    class GeneralAreaMusic {
    public:
        GENERAL_AREAS(CREATE_TRACK);

        std::vector<Track*> getTracks() {
            return {GENERAL_AREAS(GET_TRACK)};
        }
    };

    class DungeonMusic {
    public:
        DUNGEONS(CREATE_TRACK)
        
        std::vector<Track*> getTracks() {
            return {DUNGEONS(GET_TRACK)};
        }
    };

    class BossMusic {
    public:
        BOSSES(CREATE_TRACK)
        std::vector<size_t> numOfPhasesPerBoss = {
            6, 4, 6, 6, 4, 5, 6, 5, 2, 3, 1, 2
        };

        void setIsBossTrack() {
            for (auto& entry : getTracks()) {
                entry->isBossTrack = true;
            }
        }

        std::vector<Track*> getTracks() {
            return {BOSSES(GET_TRACK)};
        }
    };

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

    template <typename T>
    T getOption(ConfigVarHandle handle, T fallback) {
        T value = fallback;
        auto result = MOD_OK;
        if constexpr (std::is_same_v<T, bool>) {
            result = svc_config->get_bool(mod_ctx, handle, &value);
        } else {
            result = svc_config->get_int(mod_ctx, handle, &value);
        }
        if (handle == 0 || result != MOD_OK) {
            return fallback;
        }
        return value;
    }

    template <typename T>
    void setOption(ConfigVarHandle handle, T value) {
        if constexpr (std::is_same_v<T, bool>) {
            svc_config->set_bool(mod_ctx, handle, value);
        } else {
            svc_config->set_int(mod_ctx, handle, value);
        }
    }

    ModResult initialize(ModError* error);
    void mapCvarsToHandler();

    GeneralAreaMusic* getGeneralAreaMusic() { return &generalAreaMusic; }
    DungeonMusic* getDungeonMusic() { return &dungeonMusic; }
    BossMusic* getBossMusic() { return &bossMusic; }

    Track* getGeneralAreaTrack(size_t trackID) { return generalAreaMusic.getTracks()[trackID]; }
    Track* getDungeonTrack(size_t trackID) { return dungeonMusic.getTracks()[trackID]; }
    Track* getBossTrack(size_t trackID) { return bossMusic.getTracks()[trackID]; }

    TRACK_CVARS(DEFINE_AREA_GETTERS)
    TRACK_CVARS(DEFINE_DUNGEON_GETTERS)
    TRACK_CVARS(DEFINE_BOSS_GETTERS)

    GeneralAreaMusic generalAreaMusic;
    DungeonMusic dungeonMusic;
    BossMusic bossMusic;
};