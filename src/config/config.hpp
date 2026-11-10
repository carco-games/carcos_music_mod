#pragma once

#include "../context.hpp"
#include <mods/svc/config.h>
#include <variant>

#define GENERAL_AREAS(X)                                                        \
    X(CastleTown, "Castle Town", GA_CASTLE_TOWN)                                \
    X(Cave, "Cave", GA_CAVE)                                                    \
    X(DeathMountain, "Death Mountain", GA_DEATH_MOUNTAIN)                       \
    X(FaronWoods, "Faron Woods", GA_FARON_WOODS)                                \
    X(GerudoDesert, "Gerudo Desert", GA_GERUDO_DESERT)                          \
    X(HiddenVillage, "Hidden Village", GA_HIDDEN_VILLAGE)                       \
    X(HyruleFieldDay, "Hyrule Field Day", GA_HYRULE_FIELD_DAY)                  \
    X(HyruleFieldNight, "Hyrule Field Night", GA_HYRULE_FIELD_NIGHT)            \
    X(InsideAHouse, "Inside A House", GA_INSIDE_A_HOUSE)                        \
    X(InsideDeathMountain, "Inside Death Mountain", GA_INSIDE_DEATH_MOUNTAIN)   \
    X(KakarikoGraveyard, "Kakariko Graveyard", GA_KAKARIKO_GRAVEYARD)           \
    X(KakarikoVillage, "Kakariko Village", GA_KAKARIKO_VILLAGE)                 \
    X(KakarikoSanctuary, "Kakariko Sanctuary", GA_KAKARIKO_SANCTUARY)           \
    X(LakeHylia, "Lake Hylia", GA_LAKE_HYLIA)                                   \
    X(LostWoods, "Lost Woods", GA_LOST_WOODS)                                   \
    X(MaloMart, "Malo Mart", GA_MALO_MART)                                      \
    X(OrdonRanch, "Ordon Ranch", GA_ORDON_RANCH)                                \
    X(OrdonVillage, "Ordon Village", GA_ORDON_VILLAGE)                          \
    X(Twilight, "Twilight", GA_TWILIGHT)                                        \
    X(Shop, "Shop", GA_SHOP)

#define DUNGEONS(X)                                                     \
    X(ForestTemple, "Forest Temple", DUNG_FOREST_TEMPLE)                \
    X(GoronMines, "Goron Mines", DUNG_GORON_MINES)                      \
    X(LakebedTemple, "Lakebed Temple", DUNG_LAKEBED_TEMPLE)             \
    X(ArbitersGrounds, "Arbiter's Grounds", DUNG_ARBITERS_GROUNDS)      \
    X(SnowpeakRuins, "Snowpeak Ruins", DUNG_SNOWPEAK_RUINS)             \
    X(TempleOfTime, "Temple Of Time", DUNG_TEMPLE_OF_TIME)              \
    X(CityInTheSky, "City In The Sky", DUNG_CITY_IN_THE_SKY)            \
    X(PalaceOfTwilight, "Palace Of Twilight", DUNG_PALACE_OF_TWILIGHT)  \
    X(HyruleCastle, "Hyrule Castle", DUNG_HYRULE_CASTLE)

#define BOSS_PHASE(X, cvarName, name, phase, phaseName, trackID)    \
    X(cvarName##phase, #name " - " phaseName, trackID)

#define DIABABA(X)                                                                          \
    BOSS_PHASE(X, Diababa, Diababa, Intro, "Intro", BOSS_DIABABA_INTRO)                     \
    BOSS_PHASE(X, Diababa, Diababa, Phase1, "Phase 1", BOSS_DIABABA_PHASE_1)                \
    BOSS_PHASE(X, Diababa, Diababa, Phase2, "Phase 2", BOSS_DIABABA_PHASE_2)                \
    BOSS_PHASE(X, Diababa, Diababa, OokAppears, "Ook Appears", BOSS_DIABABA_OOK_APPEARS)    \
    BOSS_PHASE(X, Diababa, Diababa, Vuln, "Vulnerable", BOSS_DIABABA_VULN)                  \
    BOSS_PHASE(X, Diababa, Diababa, End, "Ending", BOSS_DIABABA_END)

#define FYRUS(X)                                                        \
    BOSS_PHASE(X, Fyrus, Fyrus, Intro, "Intro", BOSS_FYRUS_INTRO)       \
    BOSS_PHASE(X, Fyrus, Fyrus, Phase1, "Phase 1", BOSS_FYRUS_PHASE_1)  \
    BOSS_PHASE(X, Fyrus, Fyrus, Vuln, "Vulnerable", BOSS_FYRUS_VULN)    \
    BOSS_PHASE(X, Fyrus, Fyrus, End, "Ending", BOSS_FYRUS_END)

#define MORPHEEL(X)                                                             \
    BOSS_PHASE(X, Morpheel, Morpheel, Intro1, "Intro 1", BOSS_MORPHEEL_INTRO_1) \
    BOSS_PHASE(X, Morpheel, Morpheel, Phase1, "Phase 1", BOSS_MORPHEEL_PHASE_1) \
    BOSS_PHASE(X, Morpheel, Morpheel, Intro2, "Intro 2", BOSS_MORPHEEL_INTRO_2) \
    BOSS_PHASE(X, Morpheel, Morpheel, Phase2, "Phase 2", BOSS_MORPHEEL_PHASE_2) \
    BOSS_PHASE(X, Morpheel, Morpheel, Vuln, "Vulnerable", BOSS_MORPHEEL_VULN)   \
    BOSS_PHASE(X, Morpheel, Morpheel, End, "Ending", BOSS_MORPHEEL_END)

#define STALLORD(X)                                                             \
    BOSS_PHASE(X, Stallord, Stallord, Intro1, "Intro 1", BOSS_STALLORD_INTRO_1) \
    BOSS_PHASE(X, Stallord, Stallord, Phase1, "Phase 1", BOSS_STALLORD_PHASE_1) \
    BOSS_PHASE(X, Stallord, Stallord, Intro2, "Intro 2", BOSS_STALLORD_INTRO_2) \
    BOSS_PHASE(X, Stallord, Stallord, Phase2, "Phase 2", BOSS_STALLORD_PHASE_2) \
    BOSS_PHASE(X, Stallord, Stallord, Vuln, "Vulnerable", BOSS_STALLORD_VULN)   \
    BOSS_PHASE(X, Stallord, Stallord, End, "Ending", BOSS_STALLORD_END)

#define BLIZZETA(X)                                                             \
    BOSS_PHASE(X, Blizzeta, Blizzeta, Intro, "Intro", BOSS_BLIZZETA_INTRO)      \
    BOSS_PHASE(X, Blizzeta, Blizzeta, Phase1, "Phase 1", BOSS_BLIZZETA_PHASE_1) \
    BOSS_PHASE(X, Blizzeta, Blizzeta, Phase2, "Phase 2", BOSS_BLIZZETA_PHASE_2) \
    BOSS_PHASE(X, Blizzeta, Blizzeta, End, "Ending", BOSS_BLIZZETA_END)

#define ARMOGOHMA(X)                                                                \
    BOSS_PHASE(X, Armogohma, Armogohma, Intro, "Intro", BOSS_ARMOGOHMA_INTRO)       \
    BOSS_PHASE(X, Armogohma, Armogohma, Phase1, "Phase 1", BOSS_ARMOGOHMA_PHASE_1)  \
    BOSS_PHASE(X, Armogohma, Armogohma, Vuln, "Vulnerable", BOSS_ARMOGOHMA_VULN)    \
    BOSS_PHASE(X, Armogohma, Armogohma, Phase2, "Phase 2", BOSS_ARMOGOHMA_PHASE_2)  \
    BOSS_PHASE(X, Armogohma, Armogohma, End, "Ending", BOSS_ARMOGOHMA_END)

#define ARGOROK(X)                                                              \
    BOSS_PHASE(X, Argorok, Argorok, Intro1, "Intro 1", BOSS_ARGOROK_INTRO_1)    \
    BOSS_PHASE(X, Argorok, Argorok, Phase1, "Phase 1", BOSS_ARGOROK_PHASE_1)    \
    BOSS_PHASE(X, Argorok, Argorok, Intro2, "Intro 2", BOSS_ARGOROK_INTRO_2)    \
    BOSS_PHASE(X, Argorok, Argorok, Phase2, "Phase 2", BOSS_ARGOROK_PHASE_2)    \
    BOSS_PHASE(X, Argorok, Argorok, Vuln, "Vulnerable", BOSS_ARGOROK_VULN)      \
    BOSS_PHASE(X, Argorok, Argorok, End, "Ending", BOSS_ARGOROK_END)

#define ZANT(X)                                                     \
    BOSS_PHASE(X, Zant, Zant, Intro, "Intro", BOSS_ZANT_INTRO)      \
    BOSS_PHASE(X, Zant, Zant, Phase1, "Phase 1", BOSS_ZANT_PHASE_1) \
    BOSS_PHASE(X, Zant, Zant, Phase2, "Phase 2", BOSS_ZANT_PHASE_2) \
    BOSS_PHASE(X, Zant, Zant, Phase3, "Phase 3", BOSS_ZANT_PHASE_3) \
    BOSS_PHASE(X, Zant, Zant, Phase4, "Phase 4", BOSS_ZANT_PHASE_4)

#define PUPPET_ZELDA(X)                                                                     \
    BOSS_PHASE(X, PuppetZelda, Puppet Zelda, Intro, "Intro", BOSS_PUPPET_ZELDA_INTRO)       \
    BOSS_PHASE(X, PuppetZelda, Puppet Zelda, Phase1, "Phase 1", BOSS_PUPPET_ZELDA_PHASE_1)

#define GANON(X)                                                        \
    BOSS_PHASE(X, Ganon, Ganon, Intro, "Intro", BOSS_GANON_INTRO)       \
    BOSS_PHASE(X, Ganon, Ganon, Phase1, "Phase 1", BOSS_GANON_PHASE_1)  \
    BOSS_PHASE(X, Ganon, Ganon, Warp, "Warp", BOSS_GANON_WARP)

#define GANONDORF_HORSEBACK(X)                                                                                  \
    BOSS_PHASE(X, GanondorfHorseback, Ganondorf Horseback, Phase1, "Phase 1", BOSS_GANONDORF_HORSEBACK_PHASE_1)   

#define GANONDORF(X)                                                                \
    BOSS_PHASE(X, Ganondorf, Ganondorf, Phase1, "Phase 1", BOSS_GANONDORF_PHASE_1)  \
    BOSS_PHASE(X, Ganondorf, Ganondorf, Duel, "Duel", BOSS_GANONDORF_DUEL)

// (cvarName, name, phase, phaseName, trackID)
#define BOSSES(X)           \
    DIABABA(X)              \
    FYRUS(X)                \
    MORPHEEL(X)             \
    STALLORD(X)             \
    BLIZZETA(X)             \
    ARMOGOHMA(X)            \
    ARGOROK(X)              \
    ZANT(X)                 \
    PUPPET_ZELDA(X)         \
    GANON(X)                \
    GANONDORF_HORSEBACK(X)  \
    GANONDORF(X)

#define GET_TRACK(name) \
    &name,

#define CREATE_TRACK(cvarName, trackName)   \
    Track cvarName{trackName};

#define TRACK_CVARS(X)                  \
    X(PlayOriginal, bool, false)        \
    X(Filepath, std::string, "")        \
    X(Volume, int64_t, 70)              \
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

template <typename T>
static T getOption(ConfigVarHandle handle, T fallback) {
    T value = fallback;
    auto result = MOD_OK;
    if constexpr (std::is_same_v<T, bool>) {
        result = svc_config->get_bool(mod_ctx, handle, &value);
    } else if constexpr (std::is_same_v<T, int64_t>) {
        result = svc_config->get_int(mod_ctx, handle, &value);
    } else if constexpr (std::is_same_v<T, std::string>) {
        size_t outLength{};
        svc_config->get_string(mod_ctx, handle, NULL, 0, &outLength);
        value.resize(outLength);
        svc_config->get_string(mod_ctx, handle, value.data(), value.size() + 1, &outLength);
    }
    if (handle == 0 || result != MOD_OK) {
        return fallback;
    }
    return value;
}

template <typename T>
static void setOption(ConfigVarHandle handle, T value) {
    if constexpr (std::is_same_v<T, bool>) {
        svc_config->set_bool(mod_ctx, handle, value);
    } else if constexpr (std::is_same_v<T, int64_t>) {
        svc_config->set_int(mod_ctx, handle, value);
    } else if constexpr (std::is_same_v<T, std::string>) {
        svc_config->set_string(mod_ctx, handle, value.c_str());
    }
}

class Track {
public:
    ConfigVarHandle getPlayOriginalCvar() { return *PlayOriginal; }
    bool getPlayOriginal() { return getOption(*PlayOriginal, true); }
    void setPlayOriginal(bool value) { setOption(*PlayOriginal, value); }

    ConfigVarHandle getFilepathCvar() { return *Filepath; }
    std::string getFilepath() { return getOption<std::string>(*Filepath, ""); }
    void setFilepath(std::string value) { setOption(*Filepath, value); }

    ConfigVarHandle getVolumeCvar() { return *Volume; }
    int64_t getVolume() { return getOption<int64_t>(*Volume, 70); }
    void setVolume(int64_t value) { setOption(*Volume, value); }

    ConfigVarHandle getLoopStartPosMsCvar() { return *LoopStartPosMs; }
    int64_t getLoopStartPosMs() { return getOption(*LoopStartPosMs, 0); }
    void setLoopStartPosMs(int64_t value) { setOption(*LoopStartPosMs, value); }

    ConfigVarHandle getFadeInDurationMsCvar() { return *FadeInDurationMs; }
    int64_t getFadeInDurationMs() { return getOption(*FadeInDurationMs, 0); }
    void setFadeInDurationMs(int64_t value) { setOption(*FadeInDurationMs, value); }

    ConfigVarHandle getFadeOutDurationMsCvar() { return *FadeOutDurationMs; }
    int64_t getFadeOutDurationMs() { return getOption(*FadeOutDurationMs, 0); }
    void setFadeOutDurationMs(int64_t value) { setOption(*FadeOutDurationMs, value); }

    std::string name;
    int64_t trackType;
    int64_t trackID;
    bool isBossTrack;
    ConfigVarHandle* PlayOriginal;
    ConfigVarHandle* Filepath;
    ConfigVarHandle* Volume;
    ConfigVarHandle* LoopStartPosMs;
    ConfigVarHandle* FadeInDurationMs;
    ConfigVarHandle* FadeOutDurationMs;
};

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

    ModResult initialize(ModError* error);
    void mapCvarsToHandler();

    GeneralAreaMusic* getGeneralAreaMusic() { return &generalAreaMusic; }
    DungeonMusic* getDungeonMusic() { return &dungeonMusic; }
    BossMusic* getBossMusic() { return &bossMusic; }

    Track* getGeneralAreaTrack(size_t trackID) { return generalAreaMusic.getTracks()[trackID]; }
    Track* getDungeonTrack(size_t trackID) { return dungeonMusic.getTracks()[trackID]; }
    Track* getBossTrack(size_t trackID) { return bossMusic.getTracks()[trackID]; }
    Track* getTrack(int64_t trackType, size_t trackID) {
        switch (trackType) {
            case TRACK_GeneralArea:
                return getGeneralAreaTrack(trackID);

            case TRACK_Dungeon:
                return getDungeonTrack(trackID);

            case TRACK_Boss:
                return getBossTrack(trackID);

            // add cutscene and misc getters
        }
    }

    GeneralAreaMusic generalAreaMusic;
    DungeonMusic dungeonMusic;
    BossMusic bossMusic;

    // Carco Defaults Cvars
    ConfigVarHandle getBaseTracksFolderPathCvar() { return baseTracksFolderPath; }
    std::string getBaseTracksFolderPath() { return getOption<std::string>(baseTracksFolderPath, ""); }
    void setBaseTracksFolderPath(std::string filePath) { setOption<std::string>(baseTracksFolderPath, filePath); }
    ConfigVarHandle baseTracksFolderPath;

    TRACK_CVARS(DEFINE_AREA_GETTERS)
    TRACK_CVARS(DEFINE_DUNGEON_GETTERS)
    TRACK_CVARS(DEFINE_BOSS_GETTERS)
};