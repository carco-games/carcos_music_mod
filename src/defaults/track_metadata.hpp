#pragma once

#include "../context.hpp"
#include <cstdint>
#include <string_view>

struct BaseTrackMetadata {
    std::string_view name;
    uint32_t targetDurationMs{};
};

static constexpr BaseTrackMetadata BASE_TRACK_METADATA[] = {
    {"Armogohma", 188378},
    {"Blizzeta", 346809},
    {"Colin_Kidnapped", 321639},
    {"Diababa", 161687},
    {"End_Credits_1", 585201},
    {"End_Credits_2", 225032},
    {"Faron_Light_Spirit", 243775},
    {"Faron_Woods", 167427},
    {"Fyrus", 195441},
    {"Ganon", 168419},
    {"Ganondorf", 196749},
    {"Gerudo_Desert", 218000},
    {"Hidden_Village", 273767},
    {"History_Of_Light_And_Shadow", 196152},
    {"Hyrule_Castle", 261245},
    {"Hyrule_Castle_Overtaken", 135477},
    {"Hyrule_Field", 250688},
    {"Ilia", 230368},
    {"Into_The_Twilight", 164037},
    {"Kakariko_Village", 277127},
    {"Lake_Hylia", 221788},
    {"Midna", 289702},
    {"Midnas_Lament", 254427},
    {"Morpheel", 281184},
    {"Ook", 228403},
    {"Princess_Zelda", 334170},
    {"Puppet_Zelda", 221744},
    {"Stallord", 192669},
    {"Ralis", 242255},
    {"Zant", 198138}
};

struct AstMetadata {
    std::string_view name;
    uint32_t clipStartPosMs;
    uint32_t clipEndPosMs;
};

static constexpr AstMetadata AST_METADATA[] = {
    {"demo04_B", 0, 24776},
    {"demo06_01_a", 0, 20809},
    {"demo11_02", 0, 2604},
    {"demo35", 0, 126809},
    {"demo35", 164690, 245337},
};

enum class Operation {
    /* 0x0 */ TRIM,
    /* 0x1 */ LOOP_SETUP,
    /* 0x2 */ INSERT_AND_CUT,
    /* 0x3 */ CUT,
    /* 0x4 */ INSERT_SILENCE,
    /* 0x5 */ INSERT_AST_CLIP,
};

#define NO_FADES    \
    0, 0, 0, 0

struct ClipMetadata {
    Operation operation;
    uint32_t clipStartPosMs;
    uint32_t clipEndPosMs;
    uint32_t clipFadeInMs = 0;
    uint32_t clipFadeOutMs = 0;
    uint32_t mainTrackFadeIn = 0;
    uint32_t mainTrackFadeOut = 0;
    uint32_t clipInsertPosMs = 0;
    uint32_t newMainTrackStartPosMs = 0;
    uint32_t newMainTrackEndPosMs = 0;
};

struct Amplifications {
    int64_t amplifyAmnt;
    bool amplifyAll = true;
    uint32_t amplifyStartPosMs = 0;
    uint32_t amplifyEndPosMs = 0;
    int64_t rise = 0;
    uint32_t riseEndPosMs = 0;
};

struct VolumePoint {
    uint64_t positionMs;
    float gainDb;
};

struct VolumeEnvelope {
    std::vector<VolumePoint> points;
};

struct TrackMetadata {
    int64_t trackType;
    int64_t trackID;
    std::string_view name;
    std::string_view baseTrackName;
    std::vector<ClipMetadata> clips;
    std::vector<Amplifications> amplifications;
    std::vector<VolumeEnvelope> volumeEnvelopes;
    uint32_t loopStartPosMs = 0;
    uint32_t trackFadeOutMs = 0;
    uint32_t trackFadeInMs = 0; // Fades should be applied last
    int64_t defaultVolume = 30;
    bool shouldLoop = true;
    int64_t trackConfigFadeOutMs = 1000;
    int64_t trackConfigFadeInMs = 0;
};

static const TrackMetadata TRACK_METADATA[] = {
    { // Armogohma Intro
        TRACK_Boss, BOSS_ARMOGOHMA_INTRO, "armogohma_intro", "Armogohma",
        {
            {Operation::TRIM, 564, 14819, 0, 618},
            {Operation::INSERT_SILENCE, 4684, 6184, 0, 0, 100, 100},
            {Operation::INSERT_SILENCE, 0, 13200},
        }, {}, {}, 0, 0, 0, 30, false
    },
    { // Armogohma Phase 1
        TRACK_Boss, BOSS_ARMOGOHMA_PHASE_1, "armogohma_phase_1", "Armogohma",
        {
            {Operation::TRIM, 16235, 89995, 622},
            {Operation::LOOP_SETUP, 622, 1425, 98, 0, 0, 326, 73397, 0, 73747}
        }, {}, {}, 1425, 0, 0, 30
    },
    { // Argorok Phase 1
        TRACK_Boss, BOSS_ARGOROK_PHASE_1, "argorok_phase_1", "Morpheel",
        {
            {Operation::TRIM, 23099, 115348},
            {Operation::TRIM, 0, 68423},
            {Operation::LOOP_SETUP, 33938, 34748, 810, 0, 0, 434, 67613}
        }, {}, {}, 34748, 0, 382, 25
    },
    { // Argorok Intro 2
        TRACK_Boss, BOSS_ARGOROK_INTRO_2, "argorok_intro_2", "Morpheel",
        {
            {Operation::TRIM, 117653, 158270, 295},
            {Operation::INSERT_SILENCE, 18648, 22677, 0, 0, 100, 100},
            {Operation::INSERT_SILENCE, 0, 11000},
            // {Operation::TRIM, 0, 68423},
            // {Operation::LOOP_SETUP, 33938, 34748, 810, 0, 0, 434, 67613}
        }, {}, {}, 0, 0, 0, 30, false
    },
    { // Argorok Phase 2
        TRACK_Boss, BOSS_ARGOROK_PHASE_2, "argorok_phase_2", "Morpheel",
        {
            {Operation::TRIM, 157943, 248887},
            {Operation::TRIM, 0, 87587},
            {Operation::LOOP_SETUP, 0, 765, 0, 0, 0, 765, 86822}
        }, {}, {}, 765, 0, 713, 20
    },
    { // Blizzeta Intro
        TRACK_Boss, BOSS_BLIZZETA_INTRO, "blizzeta_a", "Blizzeta",
        {
            {Operation::TRIM, 0, 57547, 0, 1794},
            {Operation::INSERT_SILENCE, 0, 16435},
            {Operation::INSERT_SILENCE, 73982, 75873},
        }, {{8}}
    },
    { // Blizzeta Phase 1
        TRACK_Boss, BOSS_BLIZZETA_PHASE_1, "blizzeta_b", "Blizzeta",
        {
            {Operation::TRIM, 58490, 111109},
        }, {{8}}, {}, 20248
    },
    { // Blizzeta Phase 2
        TRACK_Boss, BOSS_BLIZZETA_PHASE_2, "blizzeta_c", "Blizzeta",
        {
            {Operation::TRIM, 125440, 265172}
        }, {{8}}, {}, 10357
    },
    { // Hyrule Castle (Dungeon)
        TRACK_Dungeon, DUNG_HYRULE_CASTLE_1, "d_lv09_01", "Hyrule_Castle",
        {
            {Operation::TRIM, 92611, 161083},
            {Operation::LOOP_SETUP, 0, 1590, 0, 0, 0, 3608, 66882},
        }
    },
    { // Demo 4-B
        TRACK_Cutscene, DEMO_04B, "demo04_B", "Into_The_Twilight",
        {
            {Operation::TRIM, 129649, 164037},
            {Operation::INSERT_AST_CLIP, 0, 24776, NO_FADES, 0, 24776},
            {Operation::INSERT_AND_CUT, 35046, 59164, 568, 0, 0, 1138, 33908, 0, 35046},
            {Operation::TRIM, 0, 55747}
        }, {}, {}, 0, 2381
    },
    { // Demo 6-1A
        TRACK_Cutscene, DEMO_06_01A, "demo06_01_A", "Midna",
        {
            {Operation::TRIM, 36822, 289702},
            {Operation::INSERT_AST_CLIP, 0, 20809, 0, 0, 50, 0, 0, 20809},
            {Operation::TRIM, 0, 100086},
        }, {{10, false, 20811, 52622}, {1}}, {}, 20553, 3500, 0, 5
    },
    { // Demo 7-01
        TRACK_Cutscene, DEMO_07_01, "demo07_01", "Hyrule_Castle_Overtaken",
        {
            {Operation::INSERT_SILENCE, 0, 1326},
            {Operation::TRIM, 0, 15723, 0, 1081},
            {Operation::INSERT_AST_CLIP, 14641, 23321, 2662, 0, 0, 0, 14641}
        }, {}, {}, 0, 0, 0, 15, false
    },
    { // Demo 7_02A
        TRACK_Cutscene, DEMO_07_02A, "demo07_02A", "Hyrule_Castle_Overtaken",
        {
            {Operation::TRIM, 23873, 135477},
            {Operation::INSERT_SILENCE, 0, 914},
            {Operation::INSERT_AND_CUT, 7604, 112518, 706, 0, 0, 706, 6898, 0, 7604},
            {Operation::INSERT_AND_CUT, 13829, 111812, 500, 0, 0, 500, 10394, 0, 10894},
            {Operation::INSERT_AND_CUT, 38372, 108378, 579, 0, 0, 567, 17183, 0, 17973},
            {Operation::TRIM, 0, 58737, 0, 1659},
            {Operation::INSERT_AST_CLIP, 56787, 64539, 250, 0, 0, 0, 56787}
        }, {}, {}, 0, 0, 0, 30, false
    },
    { // Demo 07_02C_03
        TRACK_Cutscene, DEMO_07_02C_03, "demo07_02c_03", "Hyrule_Castle_Overtaken",
        {
            {Operation::TRIM, 107258, 135477, 2762},
            {Operation::INSERT_SILENCE, 0, 8061},
            {Operation::INSERT_AND_CUT, 16998, 36280, 313, 0, 0, 750, 16015, 0, 16998},
            {Operation::INSERT_AST_CLIP, 23850, 54104, 505, 0, 0, 776, 23850, 0, 25267}
        }, {}, {{{{8061, 8}, {23850, 8}, {25267, 0}}}}, 0, 0, 0, 10, false
    },
    { // Demo 7-04
        TRACK_Cutscene, DEMO_07_04, "demo07_04", "Princess_Zelda",
        {
            {Operation::TRIM, 3875, 334170, 897},
            {Operation::INSERT_AST_CLIP, 0, 6186, 0, 754, 0, 0, 0, 5006, 335302},
            {Operation::LOOP_SETUP, 47196, 48339, 181, 0, 0, 0, 97039},
            {Operation::INSERT_AND_CUT, 47196, 98182, 0, 0, 0, 0, 30458, 0, 30908},
        }, {}, {}, 31601, 0, 0, 17, true
    },
    { // Demo 09_00
        TRACK_Cutscene, DEMO_09_00, "demo09_00", "Faron_Light_Spirit",
        {
            {Operation::TRIM, 47848, 78118, 311},
            {Operation::INSERT_AST_CLIP, 0, 36608, 0, 0, 0, 0, 0, 36608},
            {Operation::LOOP_SETUP, 36608, 36919, 0, 0, 0, 311, 66567},
        }, {}, {}, 36919
    },
    { // Demo 11-1
        TRACK_Cutscene, DEMO_11_01, "demo11_01", "Faron_Light_Spirit",
        {
            {Operation::TRIM, 47848, 78118, 311},
            {Operation::INSERT_AST_CLIP, 0, 31486, 0, 0, 0, 0, 0, 31486},
            {Operation::LOOP_SETUP, 31486, 31797, 0, 0, 0, 311, 61445},
        }, {}, {}, 31797, 0, 0, 40
    },
    { // Demo 11-02
        TRACK_Cutscene, DEMO_11_02, "demo11_02", "Faron_Light_Spirit",
        {
            {Operation::TRIM, 136633, 203538},
            {Operation::INSERT_AST_CLIP, 0, 2604, 0, 850, 469, 0, 0, 1704},
            {Operation::LOOP_SETUP, 39283, 39655, 0, 0, 0, 620, 68143},
            {Operation::TRIM, 0, 68509}
        }, {
            {0, false, 1994, 7974, 5, 3500},
            {0, false, 10029, 39027, 8, 13170},
            {0, false, 39470, 68509, 6, 39954}
        }, {}, 39656, 0, 0, 40
    },
    { // Demo 14-01
        TRACK_Cutscene, DEMO_14_01, "demo14_01", "Faron_Light_Spirit",
        {
            {Operation::TRIM, 47848, 78118, 311},
            {Operation::INSERT_AST_CLIP, 0, 27539, 0, 0, 0, 0, 0, 27539},
            {Operation::LOOP_SETUP, 27506, 28932, 0, 0, 0, 637, 56976},
        }, {}, {}, 28932, 0, 0, 40
    },
    { // Demo 15
        TRACK_Cutscene, DEMO_15, "demo15", "Colin_Kidnapped",
        {
            {Operation::TRIM, 9858, 67820, 0, 2028},
            {Operation::INSERT_AST_CLIP, 0, 15889, 0, 613, 0, 0, 0, 15725},
            {Operation::INSERT_SILENCE, 75716, 77322}
        }, {{3}}, {}, 0, 0, 0, 50, false
    },
    { // Demo 18_02
        TRACK_Cutscene, DEMO_18_02, "demo18_02", "History_Of_Light_And_Shadow",
        {
            {Operation::INSERT_AND_CUT, 63116, 196152, 148, 0, 0, 1877, 61525, 0, 63116},
            {Operation::INSERT_AND_CUT, 70177, 194561, 133, 0, 0, 1107, 69199, 0, 70177},
            {Operation::INSERT_AND_CUT, 79575, 193583, 20, 0, 0, 1681, 78242, 0, 79575},
            {Operation::INSERT_AND_CUT, 113429, 192250, 468, 0, 0, 1680, 111748, 0, 113429},
            {Operation::INSERT_AND_CUT, 151403, 190569, 3978, 0, 0, 2969, 147424, 0, 151403},
            {Operation::TRIM, 0, 180813}
        },
        {
            {4, true},
            {9, false, 61650, 78242},
            {0, false, 9986, 49854, 10, 19346},
            {0, false, 97593, 130799, 5, 99864},
            {0, false, 156492, 171675, 3, 168568}
        }, {}, 0, 1760
    },
    { // Demo 21_02
        TRACK_Cutscene, DEMO_21_02, "demo21_02", "Princess_Zelda",
        {
            {Operation::TRIM, 280994, 334170, 1332},
            {Operation::INSERT_SILENCE, 0, 1022},
            {Operation::INSERT_AND_CUT, 21499, 38582, 458, 2111, 0, 1438, 20061, 0, 21499},
            {Operation::INSERT_SILENCE, 37145, 39323},
        }, {}, {}, 0, 0, 0, 30, false
    },
    { // Demo 27-4628
        TRACK_Cutscene, DEMO_27_4628, "demo27-4628", "Puppet_Zelda",
        {
            {Operation::TRIM, 43269, 72183},
            {Operation::INSERT_AND_CUT, 5949, 28914, 138, 0, 0, 619, 5192, 0, 5949},
            {Operation::INSERT_SILENCE, 16299, 20063},
            {Operation::INSERT_SILENCE, 31921, 33838, 0, 0, 0, 1008}
        }, {}, {}, 0, 0, 300
    },
    { // Demo 27-5750 Loop
        TRACK_Cutscene, DEMO_27_5750_LOOP, "demo27-5750loop", "Puppet_Zelda",
        {
            {Operation::TRIM, 71731, 83200},
            {Operation::LOOP_SETUP, 3287, 3485, 0, 0, 0, 320, 11268},
        }, {}, {}, 3485, 0, 102
    },
    { // Demo 30-01A
        TRACK_Cutscene, DEMO_30_01A, "demo30_01a", "Faron_Light_Spirit",
        {
            {Operation::TRIM, 173941, 208655, 530},
            {Operation::INSERT_SILENCE, 0, 1619},
            {Operation::LOOP_SETUP, 2149, 2794, 145, 0, 0, 645, 31358}
        }, {{1}}, {}, 2794, 0, 0, 35
    },
    { // Demo 30-01B
        TRACK_Cutscene, DEMO_30_01B, "demo30_01b", "End_Credits_1",
        {
            {Operation::TRIM, 4393, 71474, 597, 1930}
        }, {{1}}, {}, 0, 0, 0, 35, false
    },
    { // Demo 30-02
        TRACK_Cutscene, DEMO_30_02, "demo30_02", "End_Credits_1",
        {
            {Operation::TRIM, 496953, 585201},
            {Operation::INSERT_SILENCE, 0, 889},
            {Operation::INSERT_AND_CUT, 13005, 89137, 1007, 0, 0, 1007, 12219, 0, 13005},
            {Operation::INSERT_AND_CUT, 60777, 88351, 0, 0, 0, 1904, 59182, 0, 61401},
        }, {{4}}, {}, 0, 0, 0, 35, false
    },
    { // Demo 35
        TRACK_Cutscene, DEMO_35, "demo35", "Ralis",
        {
            {Operation::TRIM, 127098, 242732},
            {Operation::INSERT_AST_CLIP, 0, 126809, 0, 5687, 1663, 0, 0, 121123},
            {Operation::INSERT_AST_CLIP, 164690, 245337, 665, 0, 0, 1170, 164690, 0, 165975},
            {Operation::TRIM, 0, 245337},
            {Operation::LOOP_SETUP, 84359, 85372, 402, 0, 0, 806, 244324},
        }, {}, {}, 85372
    },
    { // Diababa Phase 2
        TRACK_Boss, BOSS_DIABABA_PHASE_2, "diababa_phase_2", "Diababa",
        {
            {Operation::TRIM, 56813, 161687},
            {Operation::LOOP_SETUP, 0, 462, 169, 0, 0, 161, 76205, 0, 76366},
            // {Operation::TRIM, 0, 76304}
        }, {{3, true}}, {}, 462, 0, 169, 20
    },
    { // Ganon Demo 1
        TRACK_Boss, BOSS_GANON_INTRO, "e_ganon_d01", "Ganon",
        {
            {Operation::TRIM, 26859, 130609, 462},
            {Operation::TRIM, 0, 18848},
            {Operation::INSERT_SILENCE, 0, 3483}
        }, {{1, true}}, {}, 0, 1391, 0, 45
    },
    { // Faron Woods
        TRACK_GeneralArea, GA_FARON_WOODS, "faron_woods", "Faron_Woods",
        {
            {Operation::LOOP_SETUP, 22679, 24795, 2116, 0, 0, 0, 165311}
        }, {}, {}, 24795, 0, 0, 20
    },
    { // Fyrus Intro
        // to-do: refine intro end into phase 1 music
        TRACK_Boss, BOSS_FYRUS_INTRO, "fyrus_intro", "Fyrus",
        {
            {Operation::TRIM, 1325, 33939},
            {Operation::INSERT_SILENCE, 0, 6500},
        }, {}, {}, 0, 167, 0, 35, false, 0
    },
    { // Fyrus Main
        TRACK_Boss, BOSS_FYRUS_PHASE_1, "fyrus_main", "Fyrus",
        {
            {Operation::TRIM, 33749, 149289},
            {Operation::LOOP_SETUP, 0, 1378, 1378, 0, 0, 736, 114162},
        }, {}, {}, 1378, 0, 808, 30
    },
    { // Ganon Bgm
        TRACK_Boss, BOSS_GANON_PHASE_1, "ganon_bgm", "Ganon",
        {
            {Operation::TRIM, 45850, 108138, 157},
            {Operation::LOOP_SETUP, 0, 159, 159, 0, 0, 637, 61982},
            {Operation::TRIM, 0, 62141}
        }, {{2, true}}, {}, 159, 0, 0, 35
    },
    { // Ganondorf
        TRACK_Boss, BOSS_GANONDORF_PHASE_1, "ganondorf", "Ganondorf",
        {
            {Operation::TRIM, 263, 197010},
            {Operation::TRIM, 0, 106548},
            {Operation::LOOP_SETUP, 3504, 4130, 626, 0, 0, 920, 105921},
        }, {{4, true}}, {}, 4130, 0, 0, 20
    },
    { // Ganondorf Duel
        TRACK_Boss, BOSS_GANONDORF_DUEL, "ganondorf_duel", "Ganondorf",
        {
            {Operation::TRIM, 123553, 137364},
            {Operation::TRIM, 0, 6928},
            {Operation::LOOP_SETUP, 0, 629, 629, 0, 0, 222, 6299}
        }
    },
    { // Gerudo Desert
        TRACK_GeneralArea, GA_GERUDO_DESERT, "gerudo_desert", "Gerudo_Desert",
        {
            {Operation::TRIM, 1607, 100133},
            {Operation::LOOP_SETUP, 0, 180, 0, 0, 0, 2104, 98346}
        }, {}, {}, 180
    },
    { // Hidden Village
        TRACK_GeneralArea, GA_HIDDEN_VILLAGE, "hidden_village", "Hidden_Village",
        {
            {Operation::TRIM, 48913, 167988},
            {Operation::TRIM, 0, 117445},
            {Operation::LOOP_SETUP, 3290, 3752, 462, 0, 0, 834, 116983}
        }, {{3, true}}, {}, 3752, 0, 0, 50
    },
    { // Hyrule Field
        TRACK_GeneralArea, GA_HYRULE_FIELD_DAY, "hyrule_field", "Hyrule_Field",
        {
            {Operation::TRIM, 659, 251057},
        }, {{3, true}}, {}, 0, 4000
    },
    { // Kakariko Village
        TRACK_GeneralArea, GA_KAKARIKO_VILLAGE, "kakariko_village", "Kakariko_Village",
        {
            {Operation::TRIM, 35963, 277127},
            {Operation::TRIM, 0, 192157},
            {Operation::LOOP_SETUP, 35098, 36275, 1177, 0, 0, 2049, 190980}
        }, {}, {}, 36275, 0, 0, 40
    },
    { // Lake Hylia
        TRACK_GeneralArea, GA_LAKE_HYLIA, "lake_hylia", "Lake_Hylia",
        {
            {Operation::TRIM, 19575, 157136},
            {Operation::LOOP_SETUP, 24095, 25087, 990, 0, 0, 621, 137292}
        }, {}, {}, 25087, 0, 400
    },
    { // Midna's Lament
        // Fix loop setup
        TRACK_Misc, MISC_MIDNAS_LAMENT, "midnas_lament", "Midnas_Lament",
        {
            {Operation::TRIM, 278, 254709},
            {Operation::CUT, 124730, 194520},
            {Operation::TRIM, 0, 173813},
            // {Operation::LOOP_SETUP, 22614, 23721, 958, 0, 0, 0, 172706}
        }, {{8, true}}, {}, 23721, 0, 53, 25
    },
    { // Morpheel Intro
        TRACK_Boss, BOSS_MORPHEEL_INTRO_1, "morpheel_intro", "Morpheel",
        {
            {Operation::TRIM, 0, 23099},
            {Operation::INSERT_SILENCE, 0, 3400}
        }, {}, {}, 0, 432, 0, 20
    },
    { // Morpheel Phase 1
        TRACK_Boss, BOSS_MORPHEEL_PHASE_1, "morpheel_phase_1", "Morpheel",
        {
            {Operation::TRIM, 23099, 115348},
            {Operation::TRIM, 0, 68423},
            {Operation::LOOP_SETUP, 33938, 34748, 810, 0, 0, 434, 67613}
        }, {}, {}, 34748, 0, 382, 25
    },
    { // Morpheel Phase 2 Intro
        TRACK_Boss, BOSS_MORPHEEL_INTRO_2, "morpheel_phase_2_intro", "Morpheel",
        {
            {Operation::TRIM, 119915, 140087},
            {Operation::INSERT_SILENCE, 0, 11000, 0, 0, 504},
            {Operation::INSERT_SILENCE, 31172, 70000}
        }, {}, {}, 0, 0, 0, 20
    },
    { // Morpheel Phase 2
        TRACK_Boss, BOSS_MORPHEEL_PHASE_2, "morpheel_phase_2", "Morpheel",
        {
            {Operation::TRIM, 157943, 248887},
            {Operation::TRIM, 0, 87587},
            {Operation::LOOP_SETUP, 0, 765, 0, 0, 0, 765, 86822}
        }, {}, {}, 765, 0, 713, 20
    },
    { // Ook
        TRACK_Miniboss, MB_OOK_BATTLE, "ook", "Ook",
        {
            {Operation::TRIM, 13264, 166527},
            {Operation::LOOP_SETUP, 40127, 40595, 331, 0, 0, 3711, 151825},
            {Operation::TRIM, 0, 152156}
        }, {}, {}, 40458, 0, 0, 50
    },
    { // Our Children Taken
        TRACK_Misc, MISC_CHILDREN_TAKEN, "our_children_taken", "Ralis",
        {
            {Operation::TRIM, 699, 120430}
        }, {}, {}, 0, 5627
    },
    // { // Title // Not happy with edit
    //     TRACK_Misc, MISC_TITLE_SCREEN, "title_back", "Overture",
    //     {
    //         {Operation::TRIM, 11038, 396655, 3386},
    //         {Operation::INSERT_AND_CUT, 54861, 84257, 6693, 2988, 0, 0, 21851, 0, 28152},
    //         {Operation::INSERT_AST_CLIP, 0, 14423, 0, 4547, 0, 0, 0, 11038},
    //         {Operation::INSERT_AST_CLIP, 57011, 58371, 140, 541, 0, 0, 57011}
    //     }, {}, {}, 0, 0, 0, 30, false
    // },
    { // Puppet Zelda
        TRACK_Boss, BOSS_PUPPET_ZELDA_PHASE_1, "puppet_zelda", "Puppet_Zelda",
        {
            {Operation::TRIM, 110663, 194519},
            {Operation::LOOP_SETUP, 1980, 2098, 59, 0, 0, 920, 83738}
        }, {{1, true}}, {}, 2098, 0, 329, 20
    },
    { // Staff Roll 1
        TRACK_Cutscene, DEMO_STAFF_ROLL_01, "staff_roll01", "End_Credits_1",
        {
            {Operation::TRIM, 71377, 585201, 48},
            {Operation::INSERT_SILENCE, 0, 3778},
            {Operation::INSERT_AND_CUT, 215909, 416583, 0, 1751, 0, 673, 215105, 0, 215105}
        }, {}, {}, 0, 0, 0, 35, false
    },
    { // Staff Roll 2
        TRACK_Cutscene, DEMO_STAFF_ROLL_02, "staff_roll02", "End_Credits_2",
        {}, {}, {}, 0, 0, 0, 35, false
    },
    { // Stallord Intro
        TRACK_Boss, BOSS_STALLORD_INTRO_1, "stallord_intro_1", "Stallord",
        {
            {Operation::TRIM, 329, 27627, 0, 758},
            {Operation::INSERT_SILENCE, 0, 8000},
        }, {}, {}, 0, 0, 0, 45, false
    },
    { // Stallord Phase 1
        TRACK_Boss, BOSS_STALLORD_PHASE_1, "stallord_phase_1", "Stallord",
        {
            {Operation::TRIM, 27846, 90368},
            {Operation::LOOP_SETUP, 368, 942, 0, 0, 0, 573, 61227, 0, 61801}
        }, {}, {}, 942, 0, 0, 30
    },
    { // Stallord Intro 2
        TRACK_Boss, BOSS_STALLORD_INTRO_2, "stallord_intro_2", "Stallord",
        {
            {Operation::TRIM, 101386, 112374, 66, 292},
            {Operation::INSERT_SILENCE, 0, 18000},
        }, {}, {}, 0, 0, 0, 30, false
    },
    { // Stallord Phase 2
        TRACK_Boss, BOSS_STALLORD_PHASE_2, "stallord_phase_2", "Stallord",
        {
            {Operation::TRIM, 112374, 155136, 63},
            {Operation::LOOP_SETUP, 179, 1018, 0, 0, 0, 271, 42118, 0, 42587}
        }, {}, {}, 1018, 0, 0, 30
    },
    { // Toal Village Demo 2
        // To-do: Make loop setup
        TRACK_Cutscene, DEMO_ORDON_02, "ToalVillage_d02", "Ilia",
        {
            {Operation::TRIM, 35111, 81341},
            {Operation::INSERT_SILENCE, 0, 6961, 0, 0, 39}
        }, {{4, true}}, {}, 6961, 4103, 0, 12
    },
    { // Toal Village Demo 3
        TRACK_Cutscene, DEMO_ORDON_03, "ToalVillage_d03", "Into_The_Twilight",
        {
            {Operation::TRIM, 1618, 164037},
            {Operation::CUT, 13734, 13994},
            {Operation::INSERT_AND_CUT, 31845, 162226, 0, 0, 0, 791, 29630, 0, 30256},
            {Operation::TRIM, 0, 100696},
            {Operation::INSERT_SILENCE, 0, 2696},
            {Operation::INSERT_SILENCE, 46381, 49400},
        }, {{5, true}}, {}, 0, 1980, 0, 10, false
    },
    { // Vulnerable Theme
        TRACK_Boss, BOSS_FYRUS_VULN, "vulnerable", "Fyrus",
        {
            {Operation::TRIM, 155843, 162455},
            {Operation::LOOP_SETUP, 0, 736, 736, 0, 0, 128, 5876}
        }, {}, {}, 736, 0, 100, 30
    },
    { // Zant Phase 1
        TRACK_Boss, BOSS_ZANT_PHASE_1, "zant_phase_1", "Zant",
        {
            {Operation::TRIM, 529, 65085},
            {Operation::LOOP_SETUP, 13914, 15022, 0, 0, 0, 1108, 63448},
            {Operation::INSERT_SILENCE, 0, 800},
        }, {}, {}, 15022, 0, 0, 25
    },
};