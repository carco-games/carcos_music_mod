#include "../context.hpp"
#include <mods/svc/config.h>
#include <mods/svc/file.h>

struct Entry {
    uint64_t key{};
    std::string location, name;
};

struct Folder {
    std::string folderPath;
    std::vector<Entry> entries;
    bool limited{};
};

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
    TrackConfig(std::string name, bool isBossTrack = false, bool isMinibossTrack = false) {
        this->name = name;
        this->isBossTrack = isBossTrack;
        this->isMinibossTrack = isMinibossTrack;
    }
    std::string& getName() { return name; }
    int64_t getTrackType() { return trackType; }
    void setTrackType(int64_t value) { trackType = value; }
    int64_t getTrackID() { return trackID; }
    void setTrackID(int64_t value) { trackID = value; }
    bool getIsBossTrack() { return isBossTrack; }
    bool getIsMinibossTrack() { return isMinibossTrack; }
    ConfigBase<bool>& getPlayOriginal() { return playOriginal; }
    ConfigBase<bool>& getDuckOriginal() { return duckOriginal; }
    ConfigBase<std::string>& getFilepath() { return filepath; }
    ConfigBase<int64_t>& getVolume() { return volume; }
    ConfigBase<bool>& getShouldLoop() { return shouldLoop; }
    ConfigBase<int64_t>& getLoopStartPosMs() { return loopStartPosMs; }
    ConfigBase<int64_t>& getFadeInDurationMs() { return fadeInDurationMs; }
    ConfigBase<int64_t>& getFadeOutDurationMs() { return fadeOutDurationMs; }
    void reset() {
        playOriginal.set(true);
        duckOriginal.set(true);
        filepath.set("");
        volume.set(70);
        shouldLoop.set(false);
        loopStartPosMs.set(0);
        fadeInDurationMs.set(0);
        fadeOutDurationMs.set(0);
    }
private:
    std::string name;
    int64_t trackType{-1};
    int64_t trackID{-1};
    bool isBossTrack{false};
    bool isMinibossTrack{false};
    ConfigBase<bool> playOriginal;
    ConfigBase<bool> duckOriginal;
    ConfigBase<std::string> filepath;
    ConfigBase<int64_t> volume;
    ConfigBase<bool> shouldLoop;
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
        void resetConfigs() {
            for (size_t i = 0; i < trackConfigs.size(); ++i) {
                trackConfigs[i].reset();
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

            case TRACK_Fanfare:
                return fanfareConfigs.getTrack(trackID);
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

            case TRACK_Fanfare:
                return fanfareConfigs;
        }
    }

    ModResult registerCvars(ModError* error);
    ConfigVarHandle* getDynamicMusicCvar(int64_t trackID);

    std::string getBaseTracksFolderPath() const { return getOption<std::string>(baseTracksFolderPath, ""); }
    void setBaseTracksFolderPath(std::string filePath) { setOption<std::string>(baseTracksFolderPath, filePath); }
    Folder& getBaseTracksFolder() { return baseTracksFolder; }
    void setBaseTracksFolder(Folder folder) { baseTracksFolder = folder; }
    bool getDynamicDiababaMusic() { return getOption<bool>(dynamicDiababaMusic, true); }
    bool getDynamicFyrusMusic() { return getOption<bool>(dynamicFyrusMusic, true); }
    bool getDynamicMorpheelMusic() { return getOption<bool>(dynamicMorpheelMusic, true); }
    bool getDynamicStallordMusic() { return getOption<bool>(dynamicStallordMusic, true); }
    bool getDynamicArmogohmaMusic() { return getOption<bool>(dynamicArmogohmaMusic, true); }
    bool getDynamicArgorokMusic() { return getOption<bool>(dynamicArgorokMusic, true); }
    bool getDynamicGanonMusic() { return getOption<bool>(dynamicGanonMusic, true); }
    bool getDynamicGanondorfMusic() { return getOption<bool>(dynamicGanondorfMusic, true); }
    void setDynamicGanondorfMusic(bool value) { setOption<bool>(dynamicGanondorfMusic, value); }
private:
    ConfigGroup generalAreaConfigs{{
        {"Agitha's Castle"}, {"Castle Town"}, {"Castle Town Interior"},
        {"Cave"}, {"Chudley's Emporium"}, {"Death Mountain"}, {"Falbi's House"},
        {"Faron Woods"}, {"Fortune Teller"}, {"Gerudo Desert"}, {"Hidden Village Intro"}, {"Hidden Village"},
        {"Hyrule Field Day"}, {"Hyrule Field Night"}, {"Inside A House"},
        {"Inside Death Mountain"}, {"Kakariko Village"},
        {"Kakariko Sanctuary"}, {"Lake Hylia"}, {"Lost Woods"}, {"Malo Mart"},
        {"Minigame Room"}, {"Ordon Ranch"}, {"Ordon Village"}, {"Ordon Village Night"}, 
        {"Temple Of Time Entrance"}, {"Twilight"}, {"Shop"}, {"Snowpeak"},
        {"Zora Domain"}, {"Zora River - Twilight"},
    }, 0};

    ConfigGroup dungeonConfigs{{
        {"Forest Temple"}, {"Goron Mines"}, {"Lakebed Temple"},
        {"Arbiter's Grounds"}, {"Snowpeak Ruins"}, {"Temple Of Time"},
        {"City In The Sky"}, {"Palace Of Twilight"}, {"Hyrule Castle 1"},
        {"Hyrule Castle 2"},
    }, 1};

    ConfigGroup bossConfigs{{
        {"Diababa - Intro", true}, {"Diababa - Phase 1", true},
        {"Diababa - Phase 2", true}, {"Diababa - Ook Appears", true},
        {"Diababa - Vulnerable", true}, {"Diababa - Ending", true}, // BossDeath_d01.ast
        {"Fyrus - Intro", true}, {"Fyrus - Phase 1", true},
        {"Fyrus - Vulnerable", true}, {"Fyrus - Ending", true}, // BossDeath_d02.ast
        {"Morpheel - Intro 1", true}, {"Morpheel - Phase 1", true},
        {"Morpheel - Intro 2", true}, {"Morpheel - Phase 2", true},
        {"Morpheel - Vulnerable", true}, {"Morpheel - Ending", true}, // BossDeath_d03.ast
        {"Stallord - Intro 1", true}, {"Stallord - Phase 1", true},
        {"Stallord - Intro 2", true}, {"Stallord - Phase 2", true},
        {"Stallord - Vulnerable", true}, {"Stallord - Ending", true}, // BossDeath_d04.ast
        {"Blizzeta - Intro", true}, {"Blizzeta - Phase 1", true},
        {"Blizzeta - Phase 2", true}, {"Blizzeta - Ending", true}, // BossDeath_d05.ast
        {"Armogohma - Intro", true}, {"Armogohma - Phase 1", true},
        {"Armogohma - Vulnerable", true}, {"Armogohma - Phase 2", true}, // e_goma_d02.ast
        {"Armogohma - Ending", true}, // BossDeath_d06.ast
        {"Argorok - Intro 1", true}, {"Argorok - Phase 1", true},
        {"Argorok - Intro 2", true}, {"Argorok - Phase 2", true},
        {"Argorok - Vulnerable", true}, {"Argorok - Ending", true}, // BossDeath_d07.ast
        {"Zant - Phase 1", true}, {"Zant - Phase 2", true}, {"Zant - Phase 3", true},
        {"Zant - Phase 4", true}, {"Zant - Phase 5", true}, {"Zant - Phase 6", true},
        {"Puppet Zelda - Phase 1", true},
        {"Ganon - Intro", true}, {"Ganon - Phase 1", true},
        {"Ganon - Warp", true},
        {"Ganondorf Horseback - Phase 1", true},
        {"Ganondorf - Phase 1", true}, {"Ganondorf - Duel", true}
    }, 2};

    ConfigGroup minibossConfigs{{
        {"Ook - Intro", true}, // BoomBoss_d01.ast
        {"Ook - Battle", true},
        {"Ook - Vulnerable", true},
        {"Ook - Ending", true}, // BoomBoss_d02.ast
        {"Dangoro - Intro", true}, {"Dangoro - Battle", true}, {"Dangoro - End", true},
        {"Twilit Bloat - Intro", true}, {"Twilit Bloat - Battle", true},
        {"King Bulblin 2", true},
        {"Deku Toad - Intro", true}, {"Deku Toad - Battle", true},
        // Probably need to account for in-air change in music
        {"King Bulblin 3", true},
        {"Death Sword - Intro", true}, // e_variant_d01.ast
        {"Death Sword - Battle", true},
        {"Darkhammer - Intro", true}, {"Darkhammer - Battle", true},
        {"Darknut - Intro", true}, // e_tn_d01.ast
        {"Darknut - Battle", true},
        {"Aeralfos - Intro", true}, {"Aeralfos - Battle", true},
        {"Phantom Zant - Intro 1", true}, {"Phantom Zant - Intro 2", true},
        {"Phantom Zant - Battle", true}, {"King Bulblin 4", true},
        {"Darknut (Hyrule Castle) - Battle", true},
    }, 3};

    ConfigGroup cutsceneConfigs{{
        {"Demo 01-01 - Link And Rusl"},
        {"Demo 01-02 - Meet Ilia"}, {"Ordon Demo 01 - Ilia Takes Epona"},
        {"Ordon Demo 02 - Ilia's Theme"}, {"Ordon Demo 03 - Into The Twilight"},
        {"Demo 04B - Link Transforms"},
        {"Demo 06-01A - Meet Midna"}, {"Demo 06-01B - Get Out Of Cell"},
        {"Demo 06-02 - Meet Midna Outside Cell"},
        {"Demo 07-01 - Meet Cloaked Figure"}, {"Demo 07-02A - Hyrule Castle Taken"},
        {"Demo 07-02B - Zant's Ultimatum"}, {"Demo 07-02C-03 - Zelda's Decision & Twilight"},
        {"Demo 07-04 - Zelda Reveals Herself"},
        {"Demo 09-00 - Meet Ordona"}, {"Demo 09-01-02 - Twilight Overtakes Hyrule"},
        {"Demo 09-03 - Light Spirit Ordona"},
        {"Demo 11-00 - Faron Twilight Cleared"},
        {"Demo 11-01 - Light Spirit Faron"}, {"Demo 11-02 - Legendary Hero"},
        {"Demo 13-01 - Children In Twilight"}, // 33554470 - after load, next dialogue prompt begins music it seems
        {"Demo 13-02 - Link Will Save Us"}, // 33554471 - after load, waits for message after "dont cry, beth"
        {"Demo 14-00 - Eldin Twilight Cleared"}, {"Demo 14-01 - Light Spirit Eldin"},
        {"Demo 14-02A - Reunited With Children"}, {"Demo 14-02B - The Gorons"},
        {"Demo 36-01 - Epona Appears"}, {"Demo 36-02 - Epona Calmed"},
        {"Demo 15 - Colin Kidnapped"}, {"Horse Battle Demo 01 - Confrontation"},
        {"Horse Battle Demo 03 - Victory"}, {"Demo 16 - Colin Saved"},
        {"Demo 17-01 - Post Goron Mines"}, {"Demo 17-02 - Colin Okay"},
        {"Demo 18-00 - Lanayru Twilight Cleared"}, {"Demo 18-01 - Light Spirit Lanayru"},
        {"Demo 18-02 - History Of Light And Shadow"},
        {"Demo 19-01A - Find Ilia (A)"}, {"Demo 19-01B - Find Ilia (B)"},
        {"Demo 19-02 - Prepare Escort"}, {"Demo 35 - Prince Ralis"},
        {"Demo 20-01 - Zant Appears"}, {"Demo 20-02 - Zant Takes The Fused Shadows"},
        {"Demo 20-03 - Zant Tempts Midna"}, {"Demo 20-04 - Midna Sent To Light"},
        {"Demo 21-01 - Meet Zelda Again"}, {"Demo 21-02 - Zelda Saves Midna"},
        {"Demo 21-03 - Hyrule Castle Barrier"}, {"Demo 22-01A - Pull The Master Sword"},
        {"Demo 22-01B - Hold The Master Sword"}, {"Demo 22-02 - Find Mirror Of Twilight"},
        {"Demo 23-02 - Midna And The Twilight"}, {"Demo 23-04 - Zant Usurps The Throne"},
        {"Demo 32-390 - Mirror Of Twilight Broken"}, {"Demo 32-1060 Loop - The Sages"},
        {"Demo 32A-120 - Ganondorf"}, {"Demo 37-01 - Ilia Remembers"},
        {"Demo 24-01A - Midna Talks About The Twilight Realm"}, {"Demo 24-01B - The Twilight Princess"},
        {"Demo 24-02 - Zant Curses Midna"}, {"Demo 24-03 - Midna Finds Link"}, {"Demo 24-04 - Midna's Resolve"},
        {"Demo 33-01 - Zant Confronted"}, {"Demo 33-02 - Zant Crashes Out"},
        {"Demo 33-03 - Zant's Despair"}, {"Demo 33-04-05 - Ganondorf Appears To Zant"},
        {"Demo 25-01 - Fused Shadows Returned"}, {"Demo 25-02 - Zant's Death"},
        {"Demo 25-03 - Zant Defeated"},
        {"Demo 26 - Midna Destroys The Barrier"},
        {"Demo 27-1094 Loop - Ganondorf Revealed"}, {"Demo 27-313 - Zelda Captive"},
        {"Demo 27-4628 - Zelda Possessed"}, {"Demo 27-5750 Loop - Puppet Zelda Approaches"},
        {"Demo 27-02 - Zelda Purified"},
        {"Demo 28-01A - Zelda Revived"}, {"Demo 28-01B - Midna Fights Ganondorf"},
        {"Demo 28-02A - Ganondorf Alive"},
        {"Demo 28-03A - Light Arrows"}, {"Demo 28-03B - Zelda And Link"},
        {"Demo 29-01 - Ganondorf's Death"},
        {"Demo 30-01A - Light Spirits Revive Midna"}, {"Demo 30-01B - Link Runs To Midna"},
        {"Staff Roll 01"},
        {"Demo 30-02 - Midna Destroys Mirror Of Twilight"},
        {"Staff Roll 02"}
    }, 4};

    ConfigGroup miscConfigs{{
        {"Bridge On Fire"}, {"Canoe Ride"}, {"Children Taken"}, {"Enemy Music"}, {"Enemy Music (Twilight)"},
        {"File Select"}, {"Fishing Hole"}, {"Fish On!"}, {"Flight By Fowl"}, {"Fyer Fixing Cannon"},
        {"Game Over"}, {"Goats Minigame"}, {"Great Fairy"}, {"Hidden Skill Training"},
        // {"Get Hidden Skill"}, // ouigi_get.ast
        {"Midna's Lament"}, {"Monkey Chase"}, {"Oocoo's Theme"}, {"Plumm Fruit Game"}, {"Postman"},
        {"Resistance"}, {"River Minigame"}, {"Roll Goal Minigame"}, {"Rutela 1"}, {"Rutela 2"},
        {"Snowboarding"}, {"Snowboard - Lose"}, {"Snowboard - Win"}, {"STAR Minigame Intro"},
        {"STAR Minigame"}, {"Statue Puzzle"}, {"Sumo Wrestling Intro (Bo)"}, {"Sumo Wrestling Intro (Gor Coron)"},
        {"Sumo Wrestling"}, {"Sword Tutorial"}, {"Talking To Impaz"}, {"Talo Rescued"}, {"Taming Epona"},
        {"Title Screen"}, {"Wild Goat"},
        // {"Menu Music"}, // menu_select.ast
        // {"Talking To Impaz"}, // hiding_village_d02.ast
        {"Yeto And Yeta Embrace"}, {"Post Yeto And Yeta Embrace"},
    }, 5};

    ConfigGroup fanfareConfigs{{
        {"Big Key Chest"}, {"Fishing - Average"}, {"Fishing - Garbage"}, {"Fishing - Miss"},
        {"Fishing - New Record"}, {"Get Golden Insect"}, {"Get New Rupee"}, {"Get Poe"},
        {"Get Scent"}, {"Get Sky Character"}, {"Get Small Rupee"}, {"Heart Container"},
        {"Herding Game Won"}, {"Item Get"}, {"Small Item Get"}, {"STAR Game Won"},
    }, 6};

    std::vector<ConfigGroup*> configGroups =
        {&generalAreaConfigs, &dungeonConfigs, &bossConfigs,
         &minibossConfigs, &cutsceneConfigs, &miscConfigs, &fanfareConfigs};
    ConfigVarHandle baseTracksFolderPath;
    Folder baseTracksFolder;
    ConfigVarHandle dynamicDiababaMusic;
    ConfigVarHandle dynamicFyrusMusic;
    ConfigVarHandle dynamicMorpheelMusic;
    ConfigVarHandle dynamicStallordMusic;
    ConfigVarHandle dynamicArmogohmaMusic;
    ConfigVarHandle dynamicArgorokMusic;
    ConfigVarHandle dynamicGanonMusic;
    ConfigVarHandle dynamicGanondorfMusic;
};

Config& Z2DxGetConfig();
TrackConfig& Z2DxGetTrackConfig(int64_t type, int64_t id);
bool Z2DxGetPlayOriginal(TrackConfig& trackConfig);
bool Z2DxGetDuckOriginal(TrackConfig& trackConfig);
std::string Z2DxGetFilepath(TrackConfig& trackConfig);
int64_t Z2DxGetVolume(TrackConfig& trackConfig);
bool Z2DxGetShouldLoop(TrackConfig& trackConfig);
int64_t Z2DxGetLoopStartPosMs(TrackConfig& trackConfig);
int64_t Z2DxGetFadeInDurationMs(TrackConfig& trackConfig);
int64_t Z2DxGetFadeOutDurationMs(TrackConfig& trackConfig);
Folder& Z2DxGetBaseTracksFolder();
void Z2DxSetBaseTracksFolder(Folder folder);