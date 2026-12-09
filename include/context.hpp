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

static void check(ModResult result, const char* operation) {
    if (result != MOD_OK) {
        throw std::runtime_error{
            std::string{operation} + " failed (" + std::to_string(result) + ")."};
    }
}

enum TrackType {
    /* 0x0 */ TRACK_GeneralArea,
    /* 0x1 */ TRACK_Dungeon,
    /* 0x2 */ TRACK_Boss,
    /* 0x3 */ TRACK_Miniboss,
    /* 0x4 */ TRACK_Cutscene,
    /* 0x5 */ TRACK_Misc,
};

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

enum MinibossTracks {
    /* 0x0 */ MB_OOK_INTRO,
    /* 0x1 */ MB_OOK_BATTLE,
    /* 0x2 */ MB_OOK_VULN,
    /* 0x3 */ MB_OOK_END,
    /* 0x4 */ MB_DANGORO_INTRO,
    /* 0x5 */ MB_DANGORO_BATTLE,
    /* 0x6 */ MB_TWILIT_BLOAT_INTRO,
    /* 0x7 */ MB_TWILIT_BLOAT_BATTLE,
    /* 0x8 */ MB_DEKU_TOAD_INTRO,
    /* 0x9 */ MB_DEKU_TOAD_BATTLE,
    /* 0xA */ MB_DARKNUT_BATTLE,
    /* 0xB */ MB_PHANTOM_ZANT_INTRO_1,
    /* 0xC */ MB_PHANTOM_ZANT_INTRO_2,
    /* 0xD */ MB_PHANTOM_ZANT_BATTLE,
};

enum CutsceneTracks {
    /* 0x00 */ DEMO_PLACEHOLDER,
    /* 0x01 */ DEMO_01
};

enum MiscTracks {
    /* 0x00 */ MISC_PLACEHOLDER,
};