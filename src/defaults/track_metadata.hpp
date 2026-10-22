#pragma once

#include <cstdint>
#include <string_view>

struct TrackMetadata {
    std::string_view name;
    uint32_t targetDurationMs{};
};

static constexpr TrackMetadata TRACK_METADATA[] = {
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