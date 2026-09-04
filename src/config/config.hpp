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
    MusicEntryConfigVars twilightRealm;
    MusicEntryConfigVars shop;

    std::vector<MusicEntryConfigVars*> getEntries() {
        return {
            &castleTown, &cave, &deathMountain, &faronWoods,
            &gerudoDesert, &hiddenVillage, &hyruleFieldDay,
            &hyruleFieldNight, &insideAHouse, &insideDeathMountain,
            &kakarikoGraveyard, &kakarikoVillage, &kakarikoSanctuary,
            &lakeHylia, &lostWoods, &maloMart, &ordonRanch, &ordonVillage,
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
        {"vulnerable"},
        {"phase2"},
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
        {"phase1"}
    };
    std::vector<BossMusicPhase> ganondorf = {
        {"phase1"},
        {"duel"}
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
};

// Enum table of original tracks that can be replaced by the mod
// Must be in the same order that MusicEntryRegistry::entryInterface
// receives entries
enum Tracks {
    /* 0x00 */ TRCK_CASTLE_TOWN,
    /* 0x01 */ TRCK_CAVE,
    /* 0x02 */ TRCK_DEATH_MOUNTAIN,
    /* 0x03 */ TRCK_FARON_WOODS,
    /* 0x04 */ TRCK_GERUDO_DESERT,
    /* 0x05 */ TRCK_HIDDEN_VILLAGE,
    /* 0x06 */ TRCK_HYRULE_FIELD_DAY,
    /* 0x07 */ TRCK_HYRULE_FIELD_NIGHT,
    /* 0x08 */ TRCK_INSIDE_A_HOUSE,
    /* 0x09 */ TRCK_INSIDE_DEATH_MOUNTAIN,
    /* 0x0A */ TRCK_KAKARIKO_GRAVEYARD,
    /* 0x0B */ TRCK_KAKARIKO_VILLAGE,
    /* 0x0C */ TRCK_KAKARIKO_SANCTUARY,
    /* 0x0D */ TRCK_LAKE_HYLIA,
    /* 0x0E */ TRCK_LOST_WOODS,
    /* 0x0F */ TRCK_MALO_MART,
    /* 0x10 */ TRCK_ORDON_RANCH,
    /* 0x11 */ TRCK_ORDON_VILLAGE,
    /* 0x12 */ TRCK_TWILIGHT,
    /* 0x13 */ TRCK_TWILIGHT_REALM,
    /* 0x14 */ TRCK_SHOP,
    /* 0x15 */ TRCK_FOREST_TEMPLE,
    /* 0x16 */ TRCK_GORON_MINES,
    /* 0x17 */ TRCK_LAKEBED_TEMPLE,
    /* 0x18 */ TRCK_ARBITERS_GROUNDS,
    /* 0x19 */ TRCK_SNOWPEAK_RUINS,
    /* 0x1A */ TRCK_TEMPLE_OF_TIME,
    /* 0x1B */ TRCK_CITY_IN_THE_SKY,
    /* 0x1C */ TRCK_PALACE_OF_TWILIGHT,
    /* 0x1D */ TRCK_HYRULE_CASTLE,
    /* 0x1E */ TRCK_DIABABA_INTRO,
    /* 0x1F */ TRCK_DIABABA_PHASE_1,
    /* 0x20 */ TRCK_DIABABA_PHASE_2,
    /* 0x21 */ TRCK_DIABABA_OOK_APPEARS,
    /* 0x22 */ TRCK_DIABABA_VULN,
    /* 0x23 */ TRCK_DIABABA_END,
    /* 0x24 */ TRCK_FYRUS_INTRO,
    /* 0x25 */ TRCK_FYRUS_PHASE_1,
    /* 0x26 */ TRCK_FYRUS_VULN,
    /* 0x27 */ TRCK_FYRUS_END,
    /* 0x28 */ TRCK_MORPHEEL_INTRO_1,
    /* 0x29 */ TRCK_MORPHEEL_PHASE_1,
    /* 0x2A */ TRCK_MORPHEEL_INTRO_2,
    /* 0x2B */ TRCK_MORPHEEL_PHASE_2,
    /* 0x2C */ TRCK_MORPHEEL_VULN,
    /* 0x2D */ TRCK_MORPHEEL_END,
    /* 0x2E */ TRCK_STALLORD_INTRO_1,
    /* 0x2F */ TRCK_STALLORD_PHASE_1,
    /* 0x30 */ TRCK_STALLORD_INTRO_2,
    /* 0x31 */ TRCK_STALLORD_PHASE_2,
    /* 0x32 */ TRCK_STALLORD_VULN,
    /* 0x33 */ TRCK_STALLORD_END,
    /* 0x34 */ TRCK_BLIZZETA_INTRO,
    /* 0x35 */ TRCK_BLIZZETA_PHASE_1,
    /* 0x36 */ TRCK_BLIZZETA_PHASE_2,
    /* 0x37 */ TRCK_BLIZZETA_END,
    /* 0x38 */ TRCK_ARMOGOHMA_INTRO,
    /* 0x39 */ TRCK_ARMOGOHMA_PHASE_1,
    /* 0x3A */ TRCK_ARMOGOHMA_VULN,
    /* 0x3B */ TRCK_ARMOGOHMA_PHASE_2,
    /* 0x3C */ TRCK_ARMOGOHMA_END,
    /* 0x3D */ TRCK_ARGOROK_INTRO_1,
    /* 0x3E */ TRCK_ARGOROK_PHASE_1,
    /* 0x3F */ TRCK_ARGOROK_INTRO_2,
    /* 0x40 */ TRCK_ARGOROK_PHASE_2,
    /* 0x41 */ TRCK_ARGOROK_VULN,
    /* 0x42 */ TRCK_ARGOROK_END,
    /* 0x43 */ TRCK_ZANT_INTRO,
    /* 0x44 */ TRCK_ZANT_PHASE_1,
    /* 0x45 */ TRCK_ZANT_PHASE_2,
    /* 0x46 */ TRCK_ZANT_PHASE_3,
    /* 0x47 */ TRCK_ZANT_PHASE_4,
    /* 0x48 */ TRCK_PUPPET_ZELDA_INTRO,
    /* 0x49 */ TRCK_PUPPET_ZELDA_PHASE_1,
    /* 0x4A */ TRCK_GANON_INTRO,
    /* 0x4B */ TRCK_GANON_PHASE_1,
    /* 0x4C */ TRCK_GANON_WARP,
    /* 0x4D */ TRCK_GNDRF_HORSE_PHASE_1,
    /* 0x4E */ TRCK_GNDRF_PHASE_1,
    /* 0x4F */ TRCK_GNDRF_DUEL,
};

class MusicEntryRegistry {
public:
    class Entry {
    public:
        Entry(const char* name, bool playOriginalTrack,
            std::string trackFilepath, float volume,
            int loopStartPosMs, int fadeInDurationMs,
            int fadeOutDurationMs
        );

        enum BossFlow {
            /* 0x0 */ DYNAMIC,
            /* 0x1 */ END,
        }

        const char* name;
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
    void assignNextTracks(int main_entry_id, int next_entry_id) { entryInterface[main_entry_id].nextTracks.emplace_back(entryInterface[next_entry_id]); }
    void assignNextTracks(int main_entry_id, std::vector<int> next_entry_ids) {
        for (const auto& entry_id : next_entry_ids) {
            entryInterface[main_entry_id].nextTracks.emplace_back(entryInterface[entry_id]);
        }
    }
    void mapNextTracks();

    MusicEntries musicEntries;
    std::vector<Entry> entryInterface;
};