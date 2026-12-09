// #pragma once

#include "../context.hpp"
#include <mods/svc/config.h>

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

template <typename T>
class ConfigBase {
public:
    ConfigVarHandle& getCvar() { return cvar; }
    T value() { return getOption(cvar, fallback); }
    void set(T value) { setOption(cvar, value); }
private:
    ConfigVarHandle cvar;
    T fallback;
};

class TrackConfig {
public:
    TrackConfig(std::string name, bool isBossTrack = false) {
        this->name = name;
        this->isBossTrack = isBossTrack;
    }
    std::string& getName() { return name; }
    int64_t getTrackType() { return trackType; }
    void setTrackType(int64_t value) { trackType = value; }
    int64_t getTrackID() { return trackID; }
    void setTrackID(int64_t value) { trackID = value; }
    bool getIsBossTrack() { return isBossTrack; }
    ConfigBase<bool>& getPlayOriginal() { return playOriginal; }
    ConfigBase<std::string>& getFilepath() { return filepath; }
    ConfigBase<int64_t>& getVolume() { return volume; }
    ConfigBase<int64_t>& getLoopStartPosMs() { return loopStartPosMs; }
    ConfigBase<int64_t>& getFadeInDurationMs() { return fadeInDurationMs; }
    ConfigBase<int64_t>& getFadeOutDurationMs() { return fadeOutDurationMs; }
private:
    std::string name;
    int64_t trackType;
    int64_t trackID;
    bool isBossTrack;
    ConfigBase<bool> playOriginal;
    ConfigBase<std::string> filepath;
    ConfigBase<int64_t> volume;
    ConfigBase<int64_t> loopStartPosMs;
    ConfigBase<int64_t> fadeInDurationMs;
    ConfigBase<int64_t> fadeOutDurationMs;
};

class Config {
public:
    class ConfigGroup {
    public:
        virtual ~ConfigGroup() = default;
        std::vector<TrackConfig>& getTrackConfigs() { return trackConfigs; }
        TrackConfig& getTrack(size_t trackID) { return trackConfigs.at(trackID); }
        ConfigGroup(std::vector<TrackConfig> configs, int64_t trackType) : trackConfigs(std::move(configs)) {
            // For any config group made, automatically increment trackID for each trackConfig
            // from 0 to trackConfigs.size(). At the same time, set trackType
            for (size_t i = 0; i < trackConfigs.size(); ++i) {
                trackConfigs[i].setTrackID(i);
                trackConfigs[i].setTrackType(trackType);
            }
        }
    private:
        std::vector<TrackConfig> trackConfigs;
    };

    TrackConfig& getTrackConfig(int64_t trackType, size_t trackID) {
        switch (trackType) {
            case TRACK_GeneralArea:
                return generalAreaConfigs.getTrack(trackID);

            case TRACK_Dungeon:
                return dungeonConfigs.getTrack(trackID);

            case TRACK_Boss:
                return bossConfigs.getTrack(trackID);

            case TRACK_Miniboss:
                return minibossConfigs.getTrack(trackID);

            case TRACK_Cutscene:
                return cutsceneConfigs.getTrack(trackID);
                
            case TRACK_Misc:
                return miscConfigs.getTrack(trackID);
        }
    }

    ConfigGroup& getConfigGroup(int64_t group) {
        switch (group) {
            case TRACK_GeneralArea:
                return generalAreaConfigs;

            case TRACK_Dungeon:
                return dungeonConfigs;

            case TRACK_Boss:
                return bossConfigs;

            case TRACK_Miniboss:
                return minibossConfigs;

            case TRACK_Cutscene:
                return cutsceneConfigs;
                
            case TRACK_Misc:
                return miscConfigs;
        }
    }

    // ModResult initialize(ModError* error);
    ModResult registerCvars(ModError* error);

    std::string getBaseTracksFolderPath() { return getOption<std::string>(baseTracksFolderPath, ""); }
    void setBaseTracksFolderPath(std::string filePath) { setOption<std::string>(baseTracksFolderPath, filePath); }
private:
    ConfigGroup generalAreaConfigs{{
        {"Castle Town"}, {"Cave"}, {"Death Mountain"}, {"Faron Woods"},
        {"Gerudo Desert"}, {"Hidden Village"}, {"Hyrule Field Day"},
        {"Hyrule Field Night"}, {"Inside A House"}, {"Inside Death Mountain"},
        {"Kakariko Graveyard"}, {"Kakariko Village"}, {"Kakariko Sanctuary"},
        {"Lake Hylia"}, {"Lost Woods"}, {"Malo Mart"}, {"Ordon Ranch"},
        {"Ordon Village"}, {"Twilight"}, {"Shop"}
    }, 0};

    ConfigGroup dungeonConfigs{{
        {"Forest Temple"}, {"Goron Mines"}, {"Lakebed Temple"},
        {"Arbiter's Grounds"}, {"Snowpeak Ruins"}, {"Temple Of Time"},
        {"City In The Sky"}, {"Palace Of Twilight"}, {"Hyrule Castle"}
    }, 1};

    ConfigGroup bossConfigs{{
        {"Diababa - Intro", true}, {"Diababa - Phase 1", true},
        {"Diababa - Phase 2", true}, {"Diababa - Ook Appears", true},
        {"Diababa - Vulnerable", true}, {"Diababa - Ending", true},
        {"Fyrus - Intro", true}, {"Fyrus - Phase 1", true},
        {"Fyrus - Vulnerable", true}, {"Fyrus - Ending", true},
        {"Morpheel - Intro 1", true}, {"Morpheel - Phase 1", true},
        {"Morpheel - Intro 2", true}, {"Morpheel - Phase 2", true},
        {"Morpheel - Vulnerable", true}, {"Morpheel - Ending", true},
        {"Stallord - Intro 1", true}, {"Stallord - Phase 1", true},
        {"Stallord - Intro 2", true}, {"Stallord - Phase 2", true},
        {"Stallord - Vulnerable", true}, {"Stallord - Ending", true},
        {"Blizzeta - Intro", true}, {"Blizzeta - Phase 1", true},
        {"Blizzeta - Phase 2", true}, {"Blizzeta - Ending", true},
        {"Armogohma - Intro", true}, {"Armogohma - Phase 1", true},
        {"Armogohma - Vulnerable", true}, {"Armogohma - Phase 2", true},
        {"Armogohma - Ending", true},
        {"Argorok - Intro 1", true}, {"Argorok - Phase 1", true},
        {"Argorok - Intro 2", true}, {"Argorok - Phase 2", true},
        {"Argorok - Vulnerable", true}, {"Argorok - Ending", true},
        {"Zant - Intro", true}, {"Zant - Phase 1", true},
        {"Zant - Phase 2", true}, {"Zant - Phase 3", true},
        {"Zant - Phase 4", true},
        {"Puppet Zelda - Intro", true}, {"Puppet Zelda - Phase 1", true},
        {"Ganon - Intro", true}, {"Ganon - Phase 1", true},
        {"Ganon - Warp", true},
        {"Ganondorf Horseback - Phase 1", true},
        {"Ganondorf - Phase 1", true}, {"Ganondorf - Duel", true}
    }, 2};

    ConfigGroup minibossConfigs{{
        {"Ook - Intro", true}, {"Ook - Battle", true},
        {"Ook - Vulnerable", true}, {"Ook - Ending", true},
        {"Dangoro - Intro", true}, {"Dangoro - Battle", true},
        {"Twilit Bloat - Intro", true}, {"Twilit Bloat - Battle", true},
        {"Deku Toad - Intro", true}, {"Deku Toad - Battle", true},
        // Probably need to account for in-air change in music
        {"Darknut - Battle", true},
        {"Phantom Zant - Intro 1", true}, {"Phantom Zant - Intro 2", true},
        {"Phantom Zant - Battle", true},
    }, 3};

    ConfigGroup cutsceneConfigs{{
        {"Title Screen"}, {"Demo 01-01 - Link And Rusl"},
        {"Demo 01-02 - Meet Ilia"}, {"Ordon Demo 01 - Ilia Takes Epona"},
        {"Ordon Demo 02 - Ilia's Theme"}, {"Ordon Demo 03 - Into The Twilight"},
        {"Demo 06-01A - Meet Midna"}, {"Demo 06-01B - Get Out Of Cell"},
        {"Demo 06-02 - Meet Midna Outside Cell"},
        {"Demo 07-01 - Meet Cloaked Figure"}, {"Demo 07-02A - Hyrule Castle Taken"},
        {"Demo 07-02B - Zant's Ultimatum"}, {"Demo 07-02C-03 - Zelda's Decision & Twilight"},
        {"Demo 07-04 - Zelda Reveals Herself"},
        {"Demo 09-00 - Meet Ordona"}, {"Demo 09-01-02 - Twilight Overtakes Hyrule"},
        {"Demo 09-03 - Light Spirit Ordona"},
        {"Demo 11-01 - Faron Twilight Cleared"},
        {"Demo 11-02 - Light Spirit Faron"}, {"Demo 11-03 - Legendary Hero"},
        {"Demo 13-01 - Children In Twilight"}, {"Demo 13-02 - ???"},
        {"Demo 14-01 - Eldin Twilight Cleared"}, {"Demo 14-02 - Light Spirit Eldin"},
        {"Demo 14-03 - Reunited With Children"}, {"Demo 14-04 - The Gorons"},
        {"Demo 15 - Colin Kidnapped"}, {"King Bulblin Battle - Confrontation"},
        {"King Bulblin Battle - Victory"}, {"Demo 16 - Colin Saved"},
        {"Demo 17-01 - Goron Mines Cleared"}, {"Demo 17-02 - Colin Okay"},
        {"Demo 18-01 - Lanayru Twilight Cleared"}, {"Demo 18-02 - Light Spirit Lanayru"},
        {"Demo 18-03 - History Of Light And Shadow"},
        {"Demo 19-01 - Find Ilia (A)"}, {"Demo 19-02 - Find Ilia (B)"},
        {"Demo 19-03 - Prepare Escort"},
        {"Demo 20-01 - Meet Zant"}, {"Demo 20-02 - The Shadow Crystal"},
        {"Demo 20-03 - Zant And Midna"}, {"Demo 20-04 - Midna Sent To Light"},
        {"Demo 21-01 - Meet Zelda Again"}, {"Demo 21-02 - Zelda Saves Midna"},
        {"Demo 21-03 - ???"}, {"Demo 22-01 - Pull The Master Sword"},
        {"Demo 22-02 - Hold The Master Sword"}, {"Demo 22-03 - Find Mirror Of Twilight"},
        {"Demo 23-01 - Midna And The Twilight"}, {"Demo 23-02 - Zant Usurps The Throne"},
        {"Demo 24-01 - Palace Of Twilight"}, {"Demo 24-02 - The Twilight Princess"},
        {"Demo 24-03 - Zant Defeats Midna"}, {"Demo 24-04 - Midna Finds Link"},
        {"Demo 24-05 - Ready To Face Zant"},
        {"Demo 25-01 - Fused Shadows Returned"}, {"Demo 25-02 - Zant's Death"},
        {"Demo 25-03 - Midna Kills Zant"},
        {"Demo 26 - ???"},
        {"Demo 27-01 - Ganondorf Revealed"}, // Figure out all Demo 27 stuff
        {"Demo 28-01 - Midna And Zelda"}, {"Demo 28-02 - Midna Transforms"},
        {"Demo 28-03 - Ganondorf Alive"}, {"Demo 28-04 - Midna's Helmet Destroyed"},
        {"Demo 28-05 - The Light Arrows"}, {"Demo 28-06 - Zelda And Link"},
        {"Demo 29 - Ganondorf's Death"},
        {"Demo 30-01 - Midna Alive"}, {"Demo 30-02 - Midna Purified"},
        {"Demo 32 - ???"},
        {"Demo 33 - ???"},
        {"Demo 35 - ???"},
        {"Staff Credits (A)"}, {"Staff Credits (B)"},
        {"Midna Destorys Mirror Of Twilight"}
    }, 4};

    ConfigGroup miscConfigs{{}, 5};

    std::vector<ConfigGroup*> configGroups =
        {&generalAreaConfigs, &dungeonConfigs, &bossConfigs,
         &minibossConfigs, &cutsceneConfigs, &miscConfigs };
    ConfigVarHandle baseTracksFolderPath;
};

Config& Z2DxGetConfig();
TrackConfig& Z2DxGetTrackConfig(int64_t type, int64_t id);
bool Z2DxGetPlayOriginal(TrackConfig& trackConfig);
std::string Z2DxGetFilepath(TrackConfig& trackConfig);
int64_t Z2DxGetVolume(TrackConfig& trackConfig);
int64_t Z2DxGetLoopStartPosMs(TrackConfig& trackConfig);
int64_t Z2DxGetFadeInDurationMs(TrackConfig& trackConfig);
int64_t Z2DxGetFadeOutDurationMs(TrackConfig& trackConfig);