#pragma once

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
    MusicEntryConfigVars lostWoods;
    MusicEntryConfigVars maloMart;
    MusicEntryConfigVars ordonRanch;
    MusicEntryConfigVars ordonVillage;
    MusicEntryConfigVars twilight;
    MusicEntryConfigVars shop;

    std::vector<MusicEntryConfigVars*> getEntries() {
        return {
            &castleTown, &cave, &deathMountain, &faronWoods,
            &gerudoDesert, &hiddenVillage, &hyruleFieldDay,
            &hyruleFieldNight, &insideAHouse, &insideDeathMountain,
            &kakarikoGraveyard, &kakarikoVillage, &kakarikoSanctuary,
            &lakeHylia, &lostWoods, &maloMart, &ordonRanch, &ordonVillage,
            &twilight, &shop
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
        {"Intro"},
        {"Phase 1"},
        {"Phase 2"},
        {"Ook Appears"},
        {"Vulnerable"},
        {"Ending"}
    };
    std::vector<BossMusicPhase> fyrus = {
        {"Intro"},
        {"Phase 1"},
        {"Vulnerable"},
        {"Ending"}
    };
    std::vector<BossMusicPhase> morpheel = {
        {"Intro 1"},
        {"Phase 1"},
        {"Intro 2"},
        {"Phase 2"},
        {"Vulnerable"},
        {"Ending"}
    };
    std::vector<BossMusicPhase> stallord = {
        {"Intro 1"},
        {"Phase 1"},
        {"Intro 2"},
        {"Phase 2"},
        {"Vulnerable"},
        {"Ending"}
    };
    std::vector<BossMusicPhase> blizzeta = {
        {"Intro"},
        {"Phase 1"},
        {"Phase 2"},
        {"Ending"}
    };
    std::vector<BossMusicPhase> armogohma = {
        {"Intro"},
        {"Phase 1"},
        {"Vulnerable"},
        {"Phase 2"},
        {"Ending"}
    };
    std::vector<BossMusicPhase> argorok = {
        {"Intro 1"},
        {"Phase 1"},
        {"Intro 2"},
        {"Phase 2"},
        {"Vulnerable"},
        {"Ending"}
    };
    std::vector<BossMusicPhase> zant = {
        {"Intro"},
        {"Phase 1"},
        {"Phase 2"},
        {"Phase 3"},
        {"Phase 4"}
    };
    std::vector<BossMusicPhase> puppetZelda = {
        {"Intro"},
        {"Phase 1"}
    };
    std::vector<BossMusicPhase> ganon = {
        {"Intro"},
        {"Phase 1"},
        {"Warp"}
    };
    std::vector<BossMusicPhase> ganondorfHorseback = {
        {"Phase 1"}
    };
    std::vector<BossMusicPhase> ganondorf = {
        {"Phase 1"},
        {"Duel"}
    };
    std::vector<size_t> numOfPhasesPerBoss = {
        6, 4, 6, 6, 4, 5, 6, 5, 2, 3, 1, 2
    };

    std::vector<std::vector<BossMusicPhase>> getEntries() {
        return {
            diababa, fyrus, morpheel, stallord, blizzeta,
            armogohma, argorok, zant, puppetZelda,
            ganon, ganondorfHorseback, ganondorf
        };
    }
};

struct MusicEntries {
    GeneralAreaMusicEntries generalAreaEntries;
    DungeonMusicEntries dungeonEntries;
    BossMusicEntries bosses;

    size_t getAreaEntriesNum() {
        return generalAreaEntries.getEntries().size();
    }

    size_t getDungeonEntriesNum() {
        return dungeonEntries.getEntries().size();
    }

    size_t getBossEntriesNum() {
        size_t num = 0;
        for (auto boss : bosses.getEntries()) {
            for (auto phase : boss) {
                num++;
            }
        }
        return num;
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

class MusicEntryRegistry {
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

    ModResult registerMusicEntries(ModError* error);
    void assignNextTracks(int main_entry_id, int next_entry_id) { entryInterface[main_entry_id].nextTracks.emplace_back(&entryInterface[next_entry_id]); }
    void assignNextTracks(int main_entry_id, std::vector<int> next_entry_ids) {
        for (const auto& entry_id : next_entry_ids) {
            entryInterface[main_entry_id].nextTracks.emplace_back(&entryInterface[entry_id]);
        }
    }
    void mapNextTracks();

    MusicEntries* musicEntries;
    std::vector<Entry> entryInterface;
};