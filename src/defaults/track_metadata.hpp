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
    uint32_t trackFadeOutMs = 0; // Should be applied last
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
    { // Demo 4-B
        "demo04_B", "Into_The_Twilight",
        {
            {Operation::TRIM, 129649, 164037},
            {Operation::INSERT_AST_CLIP, 0, 24776, 0, 0, 0, 0, true, 0, 24776},
            {Operation::INSERT_AND_CUT, 35046, 59164, 568, 0, 0, 1138},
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
    }
};