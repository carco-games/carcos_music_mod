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

static bool supported_name(const std::string& name) {
    const auto dot = name.rfind('.');
    if (dot == std::string::npos) {
        return false;
    }
    auto extension = name.substr(dot + 1);
    for (auto& character : extension) {
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    }
    return extension == "mp3" || extension == "ogg" || extension == "oga" || extension == "flac" ||
           extension == "wav";
}

enum TrackType {
    /* 0x0 */ TRACK_GeneralArea,
    /* 0x1 */ TRACK_Dungeon,
    /* 0x2 */ TRACK_Boss,
    /* 0x3 */ TRACK_Miniboss,
    /* 0x4 */ TRACK_Cutscene,
    /* 0x5 */ TRACK_Misc,
    /* 0x6 */ TRACK_Fanfare,
    /* 0x7 */ TRACK_Wolf,
    /* 0x8 */ TRACK_HowlingStone,
};

enum GeneralAreaTracks {
    /* 0x00 */ GA_AGITHAS_CASTLE,
    /* 0x01 */ GA_CASTLE_TOWN,
    /* 0x02 */ GA_CASTLE_TOWN_INTERIOR,
    /* 0x03 */ GA_CAVE,
    /* 0x04 */ GA_CHUDLEYS_EMPORIUM,
    /* 0x05 */ GA_DEATH_MOUNTAIN,
    /* 0x06 */ GA_FALBIS_HOUSE
    /* 0x07 */ GA_FARON_WOODS,
    /* 0x08 */ GA_FORTUNE_TELLER,
    /* 0x09 */ GA_GERUDO_DESERT,
    /* 0x0A */ GA_HIDDEN_VILLAGE,
    /* 0x0B */ GA_HYRULE_FIELD_DAY,
    /* 0x0C */ GA_HYRULE_FIELD_NIGHT,
    /* 0x0D */ GA_INSIDE_A_HOUSE,
    /* 0x0E */ GA_INSIDE_DEATH_MOUNTAIN,
    /* 0x0F */ GA_KAKARIKO_VILLAGE,
    /* 0x10 */ GA_KAKARIKO_SANCTUARY,
    /* 0x11 */ GA_LAKE_HYLIA,
    /* 0x12 */ GA_LOST_WOODS,
    /* 0x13 */ GA_MALO_MART,
    /* 0x14 */ GA_MINIGAME_ROOM,
    /* 0x15 */ GA_ORDON_RANCH,
    /* 0x16 */ GA_ORDON_VILLAGE,
    /* 0x17 */ GA_ORDON_VILLAGE_NIGHT,
    /* 0x18 */ GA_TEMPLE_OF_TIME_ENTRANCE,
    /* 0x19 */ GA_TWILIGHT,
    /* 0x1A */ GA_SHOP,
    /* 0x1B */ GA_SNOWPEAK,
    /* 0x1C */ GA_ZORA_DOMAIN,
    /* 0x1D */ GA_ZORA_RIVER_TW,
    /* 0x1E */ GA_COUNT,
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
    /* 0x8 */ DUNG_HYRULE_CASTLE_1,
    /* 0x9 */ DUNG_HYRULE_CASTLE_2
    /* 0xA */ DUNG_COUNT,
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
    /* 0x25 */ BOSS_ZANT_PHASE_1,
    /* 0x26 */ BOSS_ZANT_PHASE_2,
    /* 0x27 */ BOSS_ZANT_PHASE_3,
    /* 0x28 */ BOSS_ZANT_PHASE_4,
    /* 0x29 */ BOSS_ZANT_PHASE_5,
    /* 0x2A */ BOSS_ZANT_PHASE_6,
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
    /* 0xA */ MB_DEATH_SWORD_INTRO,
    /* 0xB */ MB_DARKNUT_INTRO,
    /* 0xC */ MB_DARKNUT_BATTLE,
    /* 0xD */ MB_PHANTOM_ZANT_INTRO_1,
    /* 0xE */ MB_PHANTOM_ZANT_INTRO_2,
    /* 0xF */ MB_PHANTOM_ZANT_BATTLE,
};

enum CutsceneTracks {
    /* 0x00 */ DEMO_01_01,
    /* 0x01 */ DEMO_01_02,
    /* 0x02 */ DEMO_ORDON_01,
    /* 0x03 */ DEMO_ORDON_02,
    /* 0x04 */ DEMO_ORDON_03,
    /* 0x05 */ DEMO_04B,
    /* 0x06 */ DEMO_06_01A,
    /* 0x07 */ DEMO_06_01B,
    /* 0x08 */ DEMO_06_02,
    /* 0x09 */ DEMO_07_01,
    /* 0x0A */ DEMO_07_02A,
    /* 0x0B */ DEMO_07_02B,
    /* 0x0C */ DEMO_07_02C_03,
    /* 0x0D */ DEMO_07_04,
    /* 0x0E */ DEMO_09_00,
    /* 0x0F */ DEMO_09_01_02,
    /* 0x10 */ DEMO_09_03,
    /* 0x11 */ DEMO_11_00,
    /* 0x12 */ DEMO_11_01,
    /* 0x13 */ DEMO_11_02,
    /* 0x14 */ DEMO_13_01,
    /* 0x15 */ DEMO_13_02,
    /* 0x16 */ DEMO_14_00,
    /* 0x17 */ DEMO_14_01,
    /* 0x18 */ DEMO_14_02A,
    /* 0x19 */ DEMO_14_02B,
    /* 0x1A */ DEMO_36_01,
    /* 0x1B */ DEMO_36_02,
    /* 0x1C */ DEMO_15,
    /* 0x1D */ DEMO_HORSE_BATTLE_01,
    /* 0x1E */ DEMO_HORSE_BATTLE_03,
    /* 0x1F */ DEMO_16,
    /* 0x20 */ DEMO_17_01,
    /* 0x21 */ DEMO_17_02,
    /* 0x22 */ DEMO_18_00,
    /* 0x23 */ DEMO_18_01,
    /* 0x24 */ DEMO_18_02,
    /* 0x25 */ DEMO_19_01A,
    /* 0x26 */ DEMO_19_01B,
    /* 0x27 */ DEMO_19_02,
    /* 0x28 */ DEMO_35,
    /* 0x29 */ DEMO_20_01,
    /* 0x2A */ DEMO_20_02,
    /* 0x2B */ DEMO_20_03,
    /* 0x2C */ DEMO_20_04,
    /* 0x2D */ DEMO_21_01,
    /* 0x2E */ DEMO_21_02,
    /* 0x2F */ DEMO_21_03,
    /* 0x30 */ DEMO_22_01A,
    /* 0x31 */ DEMO_22_01B,
    /* 0x32 */ DEMO_22_02,
    /* 0x33 */ DEMO_23_02,
    /* 0x34 */ DEMO_23_04,
    /* 0x35 */ DEMO_32_390,
    /* 0x36 */ DEMO_32_1060_LOOP,
    /* 0x37 */ DEMO_32A_120,
    /* 0x38 */ DEMO_37_01,
    /* 0x39 */ DEMO_24_01A,
    /* 0x3A */ DEMO_24_01B,
    /* 0x3B */ DEMO_24_02,
    /* 0x3C */ DEMO_24_03,
    /* 0x3D */ DEMO_24_04,
    /* 0x3E */ DEMO_33_01,
    /* 0x3F */ DEMO_33_02,
    /* 0x40 */ DEMO_33_03,
    /* 0x41 */ DEMO_33_04_05,
    /* 0x42 */ DEMO_25_01,
    /* 0x43 */ DEMO_25_02,
    /* 0x44 */ DEMO_25_03,
    /* 0x45 */ DEMO_26,
    /* 0x46 */ DEMO_27_1094_LOOP,
    /* 0x47 */ DEMO_27_313,
    /* 0x48 */ DEMO_27_4628,
    /* 0x49 */ DEMO_27_5750_LOOP,
    /* 0x4A */ DEMO_27_02,
    /* 0x4B */ DEMO_28_01A,
    /* 0x4C */ DEMO_28_01B,
    /* 0x4D */ DEMO_28_02A,
    /* 0x4E */ DEMO_28_03A,
    /* 0x4F */ DEMO_28_03B,
    /* 0x50 */ DEMO_29_01,
    /* 0x51 */ DEMO_30_01A,
    /* 0x52 */ DEMO_30_01B,
    /* 0x53 */ DEMO_STAFF_ROLL_01,
    /* 0x54 */ DEMO_30_02,
    /* 0x55 */ DEMO_STAFF_ROLL_02,
};

enum MiscTracks {
    /* 0x00 */ MISC_TITLE_SCREEN,
    /* 0x01 */ MISC_CHILDREN_TAKEN,
    /* 0x02 */ MISC_FLIGHT_BY_FOWL,
    /* 0x03 */ MISC_FYER_FIXING_CANON,
    /* 0x04 */ MISC_GET_HIDDEN_SKILL,
    /* 0x05 */ MISC_GREAT_FAIRY,
    /* 0x06 */ MISC_MIDNAS_LAMENT,
    /* 0x07 */ MISC_MENU,
    /* 0x08 */ MISC_PLUMM_FRUIT_GAME,
    /* 0x09 */ MISC_TALKING_TO_IMPAZ,
    /* 0x0A */ MISC_RESISTANCE,
    /* 0x0B */ MISC_YETO_AND_YETA,
    /* 0x0C */ MISC_POST_YETO_AND_YETA,
};

enum FanfareTracks {
    /* 0x0 */ FF_ITEM_GET,
    /* 0x1 */ FF_ITEM_GET_MINI,
    /* 0x2 */ FF_BIG_KEY_CHEST,
    /* 0x3 */ FF_GET_NEW_RUPEE,
    /* 0x4 */ FF_HEART_CONTAINER,
    /* 0x5 */ FF_FISHING_MISS,
    /* 0x6 */ FF_FISHING_NEW_RECORD,
    /* 0x7 */ FF_FISHING_AVERAGE,
    /* 0x8 */ FF_FISHING_GARBAGE,
    /* 0x9 */ FF_GET_GOLDEN_INSECT,
    /* 0xA */ FF_GET_SCENT,
    /* 0xB */ FF_GET_POE,
    /* 0xC */ FF_GET_SMALL_RUPEE,
    /* 0xD */ FF_GET_SKY_CHARACTER,
};

enum WolfTracks {
    /* 0x00 */ WOLF_HAWK_GRASS,
    /* 0x01 */ WOLF_EPONAS_SONG,
    /* 0x02 */ WOLF_ZELDAS_LULLABY,
    /* 0x03 */ WOLF_PRELUDE_OF_LIGHT,
    /* 0x04 */ WOLF_PRELUDE_OF_LIGHT_DUET,
    /* 0x05 */ WOLF_
};

enum HowlingStones {
    /* 0x0 */ HS_SONG_OF_HEALING,
    /* 0x1 */ HS_REQUIEM_OF_SPIRIT,
    /* 0x2 */ HS_PRELUDE_OF_LIGHT,
    /* 0x3 */ HS_ZELDAS_LULLABY,
    /* 0x4 */ HS_HEROS_BALLAD,
    /* 0x5 */ HS_WINDS_REQUIEM,
    /* 0x6 */ HS_MAIN_THEME,
};

// Resistance: 33554517