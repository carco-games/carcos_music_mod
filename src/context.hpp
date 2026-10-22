#pragma once

#include "mods/service.hpp"
#include "mods/svc/log.hpp"
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>

extern "C" {
    extern ModContext* mod_ctx;
}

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

enum GeneralAreaTracks {
    /* 0x00 */ GA_CASTLE_TOWN,
    /* 0x01 */ GA_CAVE,
    /* 0x02 */ GA_DEATH_MOUNTAIN,
    /* 0x03 */ GA_FARON_WOODS,
    /* 0x04 */ GA_GERUDO_DESERT,
    /* 0x05 */ GA_HIDDEN_VILLAGE,
    /* 0x06 */ GA_HYRULE_FIELD_DAY,
    /* 0x07 */ GA_HYRULE_FIELD_NIGHT,
    /* 0x08 */ GA_INSIDE_A_HOUSE,
    /* 0x09 */ GA_INSIDE_DEATH_MOUNTAIN,
    /* 0x0A */ GA_KAKARIKO_GRAVEYARD,
    /* 0x0B */ GA_KAKARIKO_VILLAGE,
    /* 0x0C */ GA_KAKARIKO_SANCTUARY,
    /* 0x0D */ GA_LAKE_HYLIA,
    /* 0x0E */ GA_LOST_WOODS,
    /* 0x0F */ GA_MALO_MART,
    /* 0x10 */ GA_ORDON_RANCH,
    /* 0x11 */ GA_ORDON_VILLAGE,
    /* 0x12 */ GA_TWILIGHT,
    /* 0x13 */ GA_SHOP,
    /* 0x14 */ GA_COUNT,
};

enum DungeonTracks {
    /* 0x0 */ DUNG_FOREST_TEMPLE,
    /* 0x1 */ DUNG_GORON_MINES,
    /* 0x2 */ DUNG_LAKEBED_TEMPLE,
    /* 0x3 */ DUNG_ARBITERS_GROUNDS,
    /* 0x4 */ DUNG_SNOWPEAK_RUINS,
    /* 0x5 */ DUNG_TEMPLE_OF_TIME,
    /* 0x6 */ DUNG_CITY_IN_THE_SKY,
    /* 0x7 */ DUNG_PALACE_OF_TWILIGHT,
    /* 0x8 */ DUNG_HYRULE_CASTLE,
    /* 0x9 */ DUNG_COUNT,
};

enum BossTracks {
    /* 0x00 */ BOSS_DIABABA_INTRO,
    /* 0x01 */ BOSS_DIABABA_PHASE_1,
    /* 0x02 */ BOSS_DIABABA_PHASE_2,
    /* 0x03 */ BOSS_DIABABA_OOK_APPEARS,
    /* 0x04 */ BOSS_DIABABA_VULN,
    /* 0x05 */ BOSS_DIABABA_END,
    /* 0x06 */ BOSS_FYRUS_INTRO,
    /* 0x07 */ BOSS_FYRUS_PHASE_1,
    /* 0x08 */ BOSS_FYRUS_VULN,
    /* 0x09 */ BOSS_FYRUS_END,
    /* 0x0A */ BOSS_MORPHEEL_INTRO_1,
    /* 0x0B */ BOSS_MORPHEEL_PHASE_1,
    /* 0x0C */ BOSS_MORPHEEL_INTRO_2,
    /* 0x0D */ BOSS_MORPHEEL_PHASE_2,
    /* 0x0E */ BOSS_MORPHEEL_VULN,
    /* 0x0F */ BOSS_MORPHEEL_END,
    /* 0x10 */ BOSS_STALLORD_INTRO_1,
    /* 0x11 */ BOSS_STALLORD_PHASE_1,
    /* 0x12 */ BOSS_STALLORD_INTRO_2,
    /* 0x13 */ BOSS_STALLORD_PHASE_2,
    /* 0x14 */ BOSS_STALLORD_VULN,
    /* 0x15 */ BOSS_STALLORD_END,
    /* 0x16 */ BOSS_BLIZZETA_INTRO,
    /* 0x17 */ BOSS_BLIZZETA_PHASE_1,
    /* 0x18 */ BOSS_BLIZZETA_PHASE_2,
    /* 0x19 */ BOSS_BLIZZETA_END,
    /* 0x1A */ BOSS_ARMOGOHMA_INTRO,
    /* 0x1B */ BOSS_ARMOGOHMA_PHASE_1,
    /* 0x1C */ BOSS_ARMOGOHMA_VULN,
    /* 0x1D */ BOSS_ARMOGOHMA_PHASE_2,
    /* 0x1E */ BOSS_ARMOGOHMA_END,
    /* 0x1F */ BOSS_ARGOROK_INTRO_1,
    /* 0x20 */ BOSS_ARGOROK_PHASE_1,
    /* 0x21 */ BOSS_ARGOROK_INTRO_2,
    /* 0x22 */ BOSS_ARGOROK_PHASE_2,
    /* 0x23 */ BOSS_ARGOROK_VULN,
    /* 0x24 */ BOSS_ARGOROK_END,
    /* 0x25 */ BOSS_ZANT_INTRO,
    /* 0x26 */ BOSS_ZANT_PHASE_1,
    /* 0x27 */ BOSS_ZANT_PHASE_2,
    /* 0x28 */ BOSS_ZANT_PHASE_3,
    /* 0x29 */ BOSS_ZANT_PHASE_4,
    /* 0x2A */ BOSS_PUPPET_ZELDA_INTRO,
    /* 0x2B */ BOSS_PUPPET_ZELDA_PHASE_1,
    /* 0x2C */ BOSS_GANON_INTRO,
    /* 0x2D */ BOSS_GANON_PHASE_1,
    /* 0x2E */ BOSS_GANON_WARP,
    /* 0x2F */ BOSS_GANONDORF_HORSEBACK_PHASE_1,
    /* 0x30 */ BOSS_GANONDORF_PHASE_1,
    /* 0x31 */ BOSS_GANONDORF_DUEL,
    /* 0x32 */ BOSS_COUNT,
};