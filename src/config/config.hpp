#include <mods/svc/config.h>
#include "../context.hpp"
#include <variant>
#include <vector>

struct MusicEntryConfigVars {
    ConfigVarHandle playOriginalTrack;
    ConfigVarHandle trackFilepath;
    ConfigVarHandle volume;
    ConfigVarHandle loopStartPosMs;
    ConfigVarHandle fadeInDurationMs;
    ConfigVarHandle fadeOutDurationMs;
};

// Add new track entries to the corresponding struct
struct GeneralAreaMusicEntries {
    MusicEntryConfigVars castleTown;
    MusicEntryConfigVars cave;
    MusicEntryConfigVars deathMountain;
    MusicEntryConfigVars faronWoods;
    MusicEntryConfigVars gerudoDesert;
    MusicEntryConfigVars hiddenVillage;
    MusicEntryConfigVars hyruleFieldDay;
    MusicEntryConfigVars hyruleFieldNight;
    MusicEntryConfigVars insideAHouse;
    MusicEntryConfigVars insideDeathMountain;
    MusicEntryConfigVars kakarikoGraveyard;
    MusicEntryConfigVars kakarikoVillage;
    MusicEntryConfigVars kakarikoSanctuary;
    MusicEntryConfigVars lakeHylia;
    MusicEntryConfigVars maloMart;
    MusicEntryConfigVars ordonRanch;
    MusicEntryConfigVars ordonVillage;
    MusicEntryConfigVars twilight;
    MusicEntryConfigVars twilightRealm;
    MusicEntryConfigVars shop;

    std::vector<MusicEntryConfigVars*> getEntries() {
        return {
            &castleTown, &cave, &deathMountain, &faronWoods,
            &gerudoDesert, &hiddenVillage, &hyruleFieldDay,
            &hyruleFieldNight, &insideAHouse, &insideDeathMountain,
            &kakarikoGraveyard, &kakarikoVillage, &kakarikoSanctuary,
            &lakeHylia, &maloMart, &ordonRanch, &ordonVillage,
            &twilight, &twilightRealm, &shop
        };
    }
};

struct DungeonMusicEntries {
    MusicEntryConfigVars forestTemple;
    MusicEntryConfigVars goronMines;
    MusicEntryConfigVars lakebedTemple;
    MusicEntryConfigVars arbitersGrounds;
    MusicEntryConfigVars snowpeakRuins;
    MusicEntryConfigVars templeOfTime;
    MusicEntryConfigVars cityInTheSky;
    MusicEntryConfigVars palaceOfTwilight;
    MusicEntryConfigVars hyruleCastle;
    
    std::vector<MusicEntryConfigVars*> getEntries() {
        return {
            &forestTemple, &goronMines, &lakebedTemple,
            &arbitersGrounds, &snowpeakRuins, &templeOfTime,
            &cityInTheSky, &palaceOfTwilight, &hyruleCastle
        };
    }
};

struct BossMusicPhase {
    const char* name;
    MusicEntryConfigVars cvars;

    BossMusicPhase(const char* name) : name(name) {}
};

struct BossMusicEntries {
    std::vector<BossMusicPhase> diababa = {
        {"intro"},
        {"phase1"},
        {"phase2"},
        {"ookAppears"},
        {"vulnerable"},
        {"ending"}
    };
    std::vector<BossMusicPhase> fyrus = {
        {"intro"},
        {"phase1"},
        {"vulnerable"},
        {"ending"}
    };
    std::vector<BossMusicPhase> morpheel = {
        {"intro1"},
        {"phase1"},
        {"intro2"},
        {"phase2"},
        {"vulnerable"},
        {"ending"}
    };
    std::vector<BossMusicPhase> stallord = {
        {"intro1"},
        {"phase1"},
        {"intro2"},
        {"phase2"},
        {"vulnerable"},
        {"ending"}
    };
    std::vector<BossMusicPhase> blizzeta = {
        {"intro"},
        {"phase1"},
        {"phase2"},
        {"ending"}
    };
    std::vector<BossMusicPhase> armogohma = {
        {"intro"},
        {"phase1"},
        {"phase2"},
        {"vulnerable"},
        {"ending"}
    };
    std::vector<BossMusicPhase> argorok = {
        {"intro1"},
        {"phase1"},
        {"intro2"},
        {"phase2"},
        {"vulnerable"},
        {"ending"}
    };
    std::vector<BossMusicPhase> zant = {
        {"intro"},
        {"phase1"},
        {"phase2"},
        {"phase3"},
        {"phase4"}
    };
    std::vector<BossMusicPhase> puppetZelda = {
        {"intro"},
        {"phase1"}
    };
    std::vector<BossMusicPhase> ganon = {
        {"intro"},
        {"phase1"},
        {"warp"}
    };
    std::vector<BossMusicPhase> ganondorfHorseback = {
        {"intro"},
        {"phase1"}
    };
    std::vector<BossMusicPhase> ganondorf = {
        {"phase1"},
        {"duel"}
    };

    std::vector<std::vector<BossMusicPhase>*> getEntries() {
        return {
            &diababa, &fyrus, &morpheel, &stallord, &blizzeta,
            &armogohma, &argorok, &zant, &puppetZelda,
            &ganon, &ganondorfHorseback, &ganondorf
        };
    }
};

struct MusicEntries {
    GeneralAreaMusicEntries generalAreaEntries;
    DungeonMusicEntries dungeonEntries;
    BossMusicEntries bosses;
};

class MusicEntryRegistry {
public:
    struct Entry {
        const char* name;
        bool playOriginalTrack;
        std::string trackFilepath;
        float volume;
        int loopStartPosMs;
        int fadeInDurationMs;
        int fadeOutDurationMs;
        Entry* nextTrack = nullptr;
    };

    ModResult registerMusicEntries(ModError* error);

    MusicEntries musicEntries;
    std::vector<Entry> entryInterface;
};