#pragma once

#include <mods/svc/config.h>
#include "../context.hpp"
#include <variant>
#include <vector>

struct MusicEntryConfigVars {
    ConfigVarHandle PlayOriginal;
    ConfigVarHandle Filepath;
    ConfigVarHandle Volume;
    ConfigVarHandle LoopStartPosMs;
    ConfigVarHandle FadeInDurationMs;
    ConfigVarHandle FadeOutDurationMs;
    std::string name;
};

#define GET_ENTRIES(name)   \
    &name,

#define CREATE_ENTRIES(cvarName, trackName) \
    MusicEntryConfigVars cvarName;          \
    cvarName.name = trackName;

struct GeneralAreaMusicCvars {
    GENERAL_AREAS(CREATE_ENTRIES)

    std::vector<MusicEntryConfigVars*> getEntries() {
        return {GENERAL_AREAS(GET_ENTRIES)};
    }
};

struct DungeonMusicCvars {
    DUNGEONS(CREATE_ENTRIES)
    
    std::vector<MusicEntryConfigVars*> getEntries() {
        return {DUNGEONS(GET_ENTRIES)};
    }
};

struct BossMusicCvars {
    BOSSES(CREATE_ENTRIES)
    std::vector<size_t> numOfPhasesPerBoss = {
        6, 4, 6, 6, 4, 5, 6, 5, 2, 3, 1, 2
    };

    std::vector<MusicEntryConfigVars*> getEntries() {
        return {BOSSES(GET_ENTRIES)};
    }
};

// Enum table of original tracks that can be replaced by the mod
// Must be in the same order that MusicEntryRegistry::entryInterface
// receives entries
enum Tracks {
    /* 0x00 */ TRACK_CASTLE_TOWN,
    /* 0x01 */ TRACK_CAVE,
    /* 0x02 */ TRACK_DEATH_MOUNTAIN,
    /* 0x03 */ TRACK_FARON_WOODS,
    /* 0x04 */ TRACK_GERUDO_DESERT,
    /* 0x05 */ TRACK_HIDDEN_VILLAGE,
    /* 0x06 */ TRACK_HYRULE_FIELD_DAY,
    /* 0x07 */ TRACK_HYRULE_FIELD_NIGHT,
    /* 0x08 */ TRACK_INSIDE_A_HOUSE,
    /* 0x09 */ TRACK_INSIDE_DEATH_MOUNTAIN,
    /* 0x0A */ TRACK_KAKARIKO_GRAVEYARD,
    /* 0x0B */ TRACK_KAKARIKO_VILLAGE,
    /* 0x0C */ TRACK_KAKARIKO_SANCTUARY,
    /* 0x0D */ TRACK_LAKE_HYLIA,
    /* 0x0E */ TRACK_LOST_WOODS,
    /* 0x0F */ TRACK_MALO_MART,
    /* 0x10 */ TRACK_ORDON_RANCH,
    /* 0x11 */ TRACK_ORDON_VILLAGE,
    /* 0x12 */ TRACK_TWILIGHT,
    /* 0x13 */ TRACK_SHOP,
    /* 0x14 */ TRACK_FOREST_TEMPLE,
    /* 0x15 */ TRACK_GORON_MINES,
    /* 0x16 */ TRACK_LAKEBED_TEMPLE,
    /* 0x17 */ TRACK_ARBITERS_GROUNDS,
    /* 0x18 */ TRACK_SNOWPEAK_RUINS,
    /* 0x19 */ TRACK_TEMPLE_OF_TIME,
    /* 0x1A */ TRACK_CITY_IN_THE_SKY,
    /* 0x1B */ TRACK_PALACE_OF_TWILIGHT,
    /* 0x1C */ TRACK_HYRULE_CASTLE,
    /* 0x1D */ TRACK_DIABABA_INTRO,
    /* 0x1E */ TRACK_DIABABA_PHASE_1,
    /* 0x1F */ TRACK_DIABABA_PHASE_2,
    /* 0x20 */ TRACK_DIABABA_OOK_APPEARS,
    /* 0x21 */ TRACK_DIABABA_VULN,
    /* 0x22 */ TRACK_DIABABA_END,
    /* 0x23 */ TRACK_FYRUS_INTRO,
    /* 0x24 */ TRACK_FYRUS_PHASE_1,
    /* 0x25 */ TRACK_FYRUS_VULN,
    /* 0x26 */ TRACK_FYRUS_END,
    /* 0x27 */ TRACK_MORPHEEL_INTRO_1,
    /* 0x28 */ TRACK_MORPHEEL_PHASE_1,
    /* 0x29 */ TRACK_MORPHEEL_INTRO_2,
    /* 0x2A */ TRACK_MORPHEEL_PHASE_2,
    /* 0x2B */ TRACK_MORPHEEL_VULN,
    /* 0x2C */ TRACK_MORPHEEL_END,
    /* 0x2D */ TRACK_STALLORD_INTRO_1,
    /* 0x2E */ TRACK_STALLORD_PHASE_1,
    /* 0x2F */ TRACK_STALLORD_INTRO_2,
    /* 0x30 */ TRACK_STALLORD_PHASE_2,
    /* 0x31 */ TRACK_STALLORD_VULN,
    /* 0x32 */ TRACK_STALLORD_END,
    /* 0x33 */ TRACK_BLIZZETA_INTRO,
    /* 0x34 */ TRACK_BLIZZETA_PHASE_1,
    /* 0x35 */ TRACK_BLIZZETA_PHASE_2,
    /* 0x36 */ TRACK_BLIZZETA_END,
    /* 0x37 */ TRACK_ARMOGOHMA_INTRO,
    /* 0x38 */ TRACK_ARMOGOHMA_PHASE_1,
    /* 0x39 */ TRACK_ARMOGOHMA_VULN,
    /* 0x3A */ TRACK_ARMOGOHMA_PHASE_2,
    /* 0x3B */ TRACK_ARMOGOHMA_END,
    /* 0x3C */ TRACK_ARGOROK_INTRO_1,
    /* 0x3D */ TRACK_ARGOROK_PHASE_1,
    /* 0x3E */ TRACK_ARGOROK_INTRO_2,
    /* 0x3F */ TRACK_ARGOROK_PHASE_2,
    /* 0x40 */ TRACK_ARGOROK_VULN,
    /* 0x41 */ TRACK_ARGOROK_END,
    /* 0x42 */ TRACK_ZANT_INTRO,
    /* 0x43 */ TRACK_ZANT_PHASE_1,
    /* 0x44 */ TRACK_ZANT_PHASE_2,
    /* 0x45 */ TRACK_ZANT_PHASE_3,
    /* 0x46 */ TRACK_ZANT_PHASE_4,
    /* 0x47 */ TRACK_PUPPET_ZELDA_INTRO,
    /* 0x48 */ TRACK_PUPPET_ZELDA_PHASE_1,
    /* 0x49 */ TRACK_GANON_INTRO,
    /* 0x4A */ TRACK_GANON_PHASE_1,
    /* 0x4B */ TRACK_GANON_WARP,
    /* 0x4C */ TRACK_GNDRF_HORSE_PHASE_1,
    /* 0x4D */ TRACK_GNDRF_PHASE_1,
    /* 0x4E */ TRACK_GNDRF_DUEL,
};

#define ENTRY_CVARS(X)                  \
    X(PlayOriginal, bool, false)        \
    X(Filepath, std::string, "")        \
    X(Volume, float, 1.0f)              \
    X(LoopStartPosMs, int64_t, 0)       \
    X(FadeInDurationMs, int64_t, 0)     \
    X(FadeOutDurationMs, int64_t, 0)    \

#define DEFINE_AREA_GETTERS(cvar, type, default)                                        \
    ConfigVarHandle getGeneralAreaCvar##cvar(int64_t track) {                           \
        return generalAreaCvars.getEntries()[track]->cvar;                              \
    }                                                                                   \
    type getGeneralArea##cvar(int64_t track) {                                          \
        return getOption<type>(generalAreaCvars.getEntries()[track]->cvar, default);    \
    }

#define DEFINE_DUNGEON_GETTERS(cvar, type, default)                                 \
    ConfigVarHandle getDungeonCvar##cvar(int64_t track) {                           \
        return dungeonCvars.getEntries()[track]->cvar;                              \
    }                                                                               \
    type getDungeon##cvar(int64_t track) {                                          \
        return getOption<type>(dungeonCvars.getEntries()[track]->cvar, default);    \
    }

#define DEFINE_BOSS_GETTERS(cvar, type, default)                                 \
    ConfigVarHandle getBossCvar##cvar(int64_t track) {                           \
        return bossCvars.getEntries()[track]->cvar;                              \
    }                                                                               \
    type getBoss##cvar(int64_t track) {                                          \
        return getOption<type>(bossCvars.getEntries()[track]->cvar, default);    \
    }

class ConfigHandler {
public:
    class Entry {
    public:
        Entry(MusicEntryConfigVars* cvars_p, const char* name,
              bool playOriginalTrack, std::string trackFilepath, float volume,
              int loopStartPosMs, int fadeInDurationMs, int fadeOutDurationMs,
              const char* baseName
        );

        enum BossFlow {
            /* 0x0 */ DYNAMIC,
            /* 0x1 */ END,
        };

        std::string getTrackFilepath() { return trackFilepath; }

        // Pointer to the actual instance of ConfigVarHandles allows
        // for syncing settings changes wherever the music registry is used
        // (will have to make function(s) for updating values when settings change)
        // Other member variables that correspond to MusicEntryConfigVars members
        // are simply for ease of access to those cvar values
        MusicEntryConfigVars* cvars_p;
        const char* name;
        const char* baseName;
        bool playOriginalTrack;
        std::string trackFilepath;
        float volume;
        int loopStartPosMs;
        int fadeInDurationMs;
        int fadeOutDurationMs;
        std::vector<Entry*> nextTracks;
        bool playNextTrack;
    };

    ConfigHandler();
    ModResult initialize(ModError* error);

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

    GeneralAreaMusicCvars* getGeneralAreaCvars() { return &generalAreaCvars; }
    DungeonMusicCvars* getDungeonCvars() { return &dungeonCvars; }
    BossMusicCvars* getBossCvars() { return &bossCvars; }

    ENTRY_CVARS(DEFINE_AREA_GETTERS)
    ENTRY_CVARS(DEFINE_DUNGEON_GETTERS)
    ENTRY_CVARS(DEFINE_BOSS_GETTERS)

    GeneralAreaMusicCvars generalAreaCvars;
    DungeonMusicCvars dungeonCvars;
    BossMusicCvars bossCvars;
    // std::vector<Entry> entryInterface;
};