#pragma once

#include <cstdint>
#include <string_view>

struct BaseTrackMetadata {
    std::string_view name;
    uint32_t targetDurationMs{};
};

static constexpr BaseTrackMetadata BASE_TRACK_METADATA[] = {
    {"Armogohma", 188378},
    {"Blizzeta", 346809},
    {"Diababa", 161687},
    {"Faron_Light_Spirit", 243775},
    {"Faron_Woods", 167427},
    {"Fyrus", 195441},
    {"Ganon", 168419},
    {"Ganondorf", 196749},
    {"Gerudo_Desert", 218000},
    {"Hidden_Village", 273767},
    {"History_Of_Light_And_Shadow", 196152},
    {"Hyrule_Castle", 261245},
    {"Hyrule_Field", 250688},
    {"Ilia", 230368},
    {"Into_The_Twilight", 164037},
    {"Kakariko_Village", 277127},
    {"Lake_Hylia", 221788},
    {"Midna", 289702},
    {"Midnas_Lament", 254427},
    {"Morpheel", 281184},
    {"Ook", 228403},
    {"Puppet_Zelda", 221744},
    {"Ralis", 242255},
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

struct ClipMetadata {
    Operation operation;
    uint32_t clipStartPosMs;
    uint32_t clipEndPosMs;
    uint32_t clipFadeInMs = 0;
    uint32_t clipFadeOutMs = 0;
    uint32_t mainTrackFadeOutToClipMs = 0;
    uint32_t mainTrackFadeInFromClipMs = 0;
    bool isAstClip = false;
    uint32_t clipInsertPosMs = 0;
    uint32_t newMainTrackPosMs = 0;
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

struct TrackMetadata {
    std::string_view name;
    std::string_view baseTrackName;
    std::vector<ClipMetadata> clips;
    std::vector<Amplifications> amplifications;
    uint32_t loopStartPosMs = 0;
    uint32_t trackFadeOutMs = 0;
    uint32_t trackFadeInMs = 0; // Fades should be applied last
};

static const TrackMetadata TRACK_METADATA[] = {
    /* Structure:
        // todo
    */
    { // Blizzeta Intro
        "blizzeta_a", "Blizzeta",
        {
            {Operation::TRIM, 0, 57547, 0, 1794},
            {Operation::INSERT_SILENCE, 0, 16435},
            {Operation::INSERT_SILENCE, 73982, 75873},
        }, {{8}}
    },
    { // Blizzeta Phase 1
        "blizzeta_b", "Blizzeta",
        {
            {Operation::TRIM, 57490, 111109},
        }, {{8}}, 20248
    },
    { // Blizzeta Phase 2
        "blizzeta_c", "Blizzeta",
        {
            {Operation::TRIM, 125440, 265172}
        }, {{8}}, 10357
    },
    { // Hyrule Castle (Dungeon)
        "d_lv09_01", "Hyrule_Castle",
        {
            {Operation::TRIM, 92611, 161083},
            {Operation::LOOP_SETUP, 0, 1590, 0, 0, 3608, 0, false, 66882},
        }
    },
    { // Demo 4-B
        "demo04_B", "Into_The_Twilight",
        {
            {Operation::TRIM, 129649, 164037},
            {Operation::INSERT_AST_CLIP, 0, 24776, 0, 0, 0, 0, true, 0, 24776},
            {Operation::INSERT_AND_CUT, 35046, 59164, 568, 0, 1138, 0, false, 33908},
            {Operation::TRIM, 0, 55747}
        }, {}, 0, 2381
    },
    { // Demo 6-1A
        "demo06_01_A", "Midna",
        {
            {Operation::TRIM, 36822, 289702},
            {Operation::INSERT_AST_CLIP, 0, 20809, 0, 0, 0, 50, true, 0, 20809},
            {Operation::TRIM, 0, 100086},
        }, {{10, false, 20811, 52622}}, 20553, 3500
    },
    { // Demo 11-1
        "demo11_01", "Faron_Light_Spirit",
        {
            {Operation::CUT, 22000, 47804, 0, 0, 2341, 283},
            {Operation::INSERT_SILENCE, 25804, 28330},
            {Operation::TRIM, 0, 54491},
            {Operation::LOOP_SETUP, 24496, 24890, 0, 0, 250, 0, false, 54097},
            {Operation::INSERT_SILENCE, 0, 7163},
        }, {
            {0, false, 7000, 29347, 4, 19300},
            {5, false, 31511, 61654}
        }, 32053
    },
    { // Demo 11-02
        "demo11_02", "Faron_Light_Spirit",
        {
            {Operation::TRIM, 136633, 203538},
            {Operation::INSERT_AST_CLIP, 0, 2604, 0, 850, 0, 469, true, 0, 1704},
            {Operation::LOOP_SETUP, 39283, 39655, 0, 0, 620, 0, false, 68143},
            {Operation::TRIM, 0, 68509}
        }, {
            {0, false, 1994, 7974, 5, 3500},
            {0, false, 10029, 39027, 8, 13170},
            {0, false, 39470, 68509, 6, 39954}
        }, 39656
    },
    { // Demo 18_02
        "demo18_02", "History_Of_Light_And_Shadow",
        {
            {Operation::INSERT_AND_CUT, 63116, 196152, 148, 0, 1877, 0, false, 61525},
            {Operation::INSERT_AND_CUT, 70177, 194561, 133, 0, 1107, 0, false, 69199},
            {Operation::INSERT_AND_CUT, 113429, 192250, 468, 0, 1680, 0, false, 111748},
            {Operation::INSERT_AND_CUT, 151403, 190569, 3978, 0, 2969, 0, false, 147424},
            {Operation::TRIM, 0, 180813}
        },
        {
            {4, true},
            {9, false, 61650, 78242},
            {0, false, 9986, 49854, 10, 19346},
            {0, false, 97593, 130799, 5, 99864},
            {0, false, 156492, 171675, 3, 168568}
        }, 0, 1760
    },
    { // Demo 27-4628
        "demo27-4628", "Puppet_Zelda",
        {
            {Operation::TRIM, 43269, 72183},
            {Operation::INSERT_AND_CUT, 5949, 28914, 138, 0, 619, 0, false, 5192},
            {Operation::INSERT_SILENCE, 16299, 20063},
            {Operation::INSERT_SILENCE, 31921, 33838, 0, 0, 1008}
        }, {}, 0, 0, 300
    },
    { // Demo 27-5750 Loop
        "demo27-5750loop", "Puppet_Zelda",
        {
            {Operation::TRIM, 71731, 83200},
            {Operation::LOOP_SETUP, 3287, 3485, 0, 0, 320, 0, false, 11268},
        }, {}, 3485, 0, 102
    },
    { // Demo 35
        "demo35", "Ralis",
        {
            {Operation::TRIM, 127098, 242732},
            {Operation::INSERT_AST_CLIP, 0, 126809, 0, 5687, 0, 1663, true, 0, 121123},
            {Operation::INSERT_AST_CLIP, 164690, 245337, 665, 0, 1170, 0, true, 164690, 0, 165975},
            {Operation::TRIM, 0, 245337},
            {Operation::LOOP_SETUP, 84359, 85372, 402, 0, 806, 0, false, 244324},
        }, {}, 85372
    },
    { // Diababa Phase 2
        "diababa_phase_2", "Diababa",
        {
            {Operation::TRIM, 56813, 161687},
            {Operation::LOOP_SETUP, 0, 169, 169, 0, 169, 0, false, 76140},
            {Operation::TRIM, 0, 76304}
        }, {{3, true}}, 169, 0, 169
    },
    { // Ganon Demo 1
        "e_ganon_d01", "Ganon",
        {
            {Operation::TRIM, 26859, 130609, 462},
            {Operation::TRIM, 0, 18848},
            {Operation::INSERT_SILENCE, 0, 3483}
        }, {{1, true}}, 0, 1391
    },
    { // Fyrus Intro
        "fyrus_intro", "Fyrus",
        {
            {Operation::TRIM, 1325, 33939},
            {Operation::INSERT_SILENCE, 0, 6500},
        }, {}, 0, 167
    },
    { // Fyrus Main
        "fyrus_main", "Fyrus",
        {
            {Operation::TRIM, 33749, 149289},
            {Operation::LOOP_SETUP, 0, 1378, 1378, 0, 736, 0, false, 114162},
        }, {}, 1378, 0, 808
    },
    { // Vulnerable Theme
        "vulnerable", "Fyrus",
        {
            {Operation::TRIM, 155843, 162455},
            {Operation::LOOP_SETUP, 0, 736, 736, 0, 128, 0, false, 5876}
        }, {}, 736
    }
};