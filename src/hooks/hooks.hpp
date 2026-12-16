#pragma once

#include "../context.hpp"

#define POST_HOOK(entry, function, error_msg)               \
    result = mods::hook::add_post<entry>(function);         \
    if (result != MOD_OK) {                                 \
        return mods::set_error(error, result, error_msg);   \
    }

#define PRE_HOOK(entry, function, error_msg)                \
    result = mods::hook::add_pre<entry>(function);          \
    if (result != MOD_OK) {                                 \
        return mods::set_error(error, result, error_msg);   \
    }

#define REPLACE_HOOK(entry, function, error_msg)            \
    result = mods::hook::replace<entry>(function);          \
    if (result != MOD_OK) {                                 \
        return mods::set_error(error, result, error_msg);   \
    }

class HooksManager {
public:
    ModResult initialize(ModError* error);
};

enum DemoIDs {
    /* Demo 01_01 */            D_ID_01_01 = 33554507,
    /* Demo 01_02 */            D_ID_01_02,
    /* Demo Ordon 01 */         D_ID_ORDON_01 = 33554449,
    /* Demo Ordon 02 */         D_ID_ORDON_02,
    /* Demo Ordon 03 */         D_ID_ORDON_03,
    /* Demo 04B */              D_ID_04B = 33554455,
    /* Demo 06_01A */           D_ID_06_01A = 33554459,
    /* Demo 06_01B */           D_ID_06_01B,
    /* Demo 06_02 */            D_ID_06_02,
    /* Demo 07_01 */            D_ID_07_01 = 33554465,
    /* Demo 07_02A */           D_ID_07_02A = 33554518,
    /* Demo 07_02B */           D_ID_07_02B = 33554519,
    /* Demo 07_02C_03 */        D_ID_07_02C_03 = 33554520,
    /* Demo 07_04 */            D_ID_07_04 = 33554466,
    /* Demo 09-00 */            D_ID_09_00 = 33554456,
    /* Demo 09-01-02 */         D_ID_09_01_02 = 33554457,
    /* Demo 09-03 */            D_ID_09_03 = 33554458,
    /* Demo 11-00 */            D_ID_11_00 = 33554536,
    /* Demo 11-01 */            D_ID_11_01 = 33554439,
    /* Demo 11-02 */            D_ID_11_02 = 33554440,
    /* Demo 13-01 */            D_ID_13_01 = 33554470,
    /* Demo 13-02 */            D_ID_13_02 = 33554471,
    /* Demo 14-00 */            D_ID_14_00 = 33554537,
    /* Demo 14-01 */            D_ID_14_01 = 33554441,
    /* Demo 14-02A */           D_ID_14_02A = 33554468,
    /* Demo 14-02B */           D_ID_14_02B = 33554469,
    /* Demo 36-01 */            D_ID_36_01 = 33554473,
    // /* Demo 36-02 */            D_ID_36_02,
    /* Demo 15 */               D_ID_15 = 33554463,
    /* Horse Battle Demo 01 */  D_ID_HORSE_BATTLE_01 = 33554447,
    /* Horse Battle Demo 03 */  D_ID_HORSE_BATTLE_03 = 33554448,
    /* Demo 16 */               D_ID_16 = 33554472,
    /* Demo 17-01 */            D_ID_17_01 = 33554475,
    /* Demo 17-02 */            D_ID_17_02 = 33554476,
    /* Demo 18-00 */            D_ID_18_00 = 33554538,
    /* Demo 18-01 */            D_ID_18_01 = 33554489,
    /* Demo 18-02 */            D_ID_18_02 = 33554490,
    /* Demo 19-01A */           D_ID_19_01A = 33554477,
    /* Demo 19-01B */           D_ID_19_01B = 33554436,
    // /* Demo 19-01C ??? */
    /* Demo 19-02 */            D_ID_19_02 = 33554479,
    /* Demo 35 */               D_ID_35 = 33554434,
    /* Demo 20-01 */            D_ID_20_01 = 33554532,
    /* Demo 20-02 */            D_ID_20_02 = 33554533,
    /* Demo 20-03 */            D_ID_20_03 = 33554534,
    /* Demo 20-04 */            D_ID_20_04 = 33554535,
    /* Demo 21-01 */            D_ID_21_01 = 33554483,
    /* Demo 21-02 */            D_ID_21_02 = 33554484,
    /* Demo 21-03 */            D_ID_21_03 = 33554558,
    /* Demo 22-01A */           D_ID_22_01A = 33554480,
    /* Demo 22-01B */           D_ID_22_01B = 33554481,
    /* Demo 22-02 */            D_ID_22_02 = 33554482,
    /* Demo 23-02 */            D_ID_23_02 = 33554485,
    /* Demo 23-04 */            D_ID_23_04 = 33554486,
    /* Demo 32-390 */           D_ID_32_390 = 33554553,
    /* Demo 32_1069_Loop */     D_ID_32_1060_LOOP = 33554554,
    /* Demo 32A-120 */          D_ID_32A_120 = 33554555,
    /* Demo 37-01 */            D_ID_37_01 = 33554437,
    /* Demo 24-01A */           D_ID_24_01A = 33554512,
    /* Demo 24-01B */           D_ID_24_01B = 33554513,
    /* Demo 24-02 */            D_ID_24_02 = 33554514,
    /* Demo 24-03 */            D_ID_24_03 = 33554515,
    /* Demo 24-04 */            D_ID_24_04 = 33554516,
    /* Demo 33-01 */            D_ID_33_01 = 33554491,
    /* Demo 33-02 */            D_ID_33_02 = 33554492,
    /* Demo 33-03 */            D_ID_33_03 = 33554493,
    /* Demo 33-04-05 */         D_ID_33_04_05 = 33554494,
    /* Demo 25-01 */            D_ID_25_01 = 33554500,
    /* Demo 25-02 */            D_ID_25_02 = 33554501,
    /* Demo 25-03 */            D_ID_25_03 = 33554502,
    /* Demo 26 */               D_ID_26 = 33554528,
    /* Demo 27-1094 Loop */     D_ID_27_1094_LOOP = 33554549,
    /* Demo 27-313 */           D_ID_27_313 = 33554550,
    /* Demo 27-4628 */          D_ID_27_4628 = 33554551,
    /* Demo 27-5750 */          D_ID_27_5750 = 33554552,
    /* Demo 27-02 */            D_ID_27_02 = 33554529,
    /* Ganon Demo 01 */         D_ID_GANON_DEMO_01 = 33554530,
    /* Demo 28-01A */           D_ID_28_01A = 33554539,
    /* Demo 28-01B */           D_ID_28_01B = 33554540,
    /* Demo 28-02A */           D_ID_28_02A = 33554541,
    /* Demo 28-03A */           D_ID_28_03A = 33554543,
    /* Demo 28-03B */           D_ID_28_03B = 33554544,
    /* Demo 29-01 */            D_ID_29_01 = 33554506,
    /* Demo 30-01A */           D_ID_30_01A = 33554545,
    /* Demo 30-01B */           D_ID_30_01B = 33554546,
    /* Staff Roll 01 */         D_ID_STAFF_ROLL_01 = 33554547,
    /* Demo 30-02 */            D_ID_30_02 = 33554499,
    /* Staff Roll 02 */         D_ID_STAFF_ROLL_02 = 33554548
};