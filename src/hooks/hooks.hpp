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
    /* Demo 01_01 */        D_ID_01_01 = 33554507,
    /* Demo 01_02 */        D_ID_01_02,
    /* Demo Ordon 01 */     D_ID_ORDON_01 = 33554449,
    /* Demo Ordon 02 */     D_ID_ORDON_02,
    /* Demo Ordon 03 */     D_ID_ORDON_03,
    /* Demo 04B */          D_ID_04B = 33554455,
    /* Demo 06_01A */       D_ID_06_01A = 33554459,
    /* Demo 06_01B */       D_ID_06_01B,
    /* Demo 06_02 */        D_ID_06_02,
    /* Demo 07_01 */        D_ID_07_01 = 33554465,
    /* Demo 07_02A */       D_ID_07_02A = 33554518,
    /* Demo 07_02B */       D_ID_07_02B = 33554519,
    /* Demo 07_02C_03 */    D_ID_07_02C_03 = 33554520,
    /* Demo 07_04 */        D_ID_07_04 = 33554466,
    /* Demo 09-00 */        D_ID_09_00 = 33554456,
    /* Demo 09-01-02 */     D_ID_09_01_02 = 33554457,
    /* Demo 09-03 */        D_ID_09_03 = 33554458,
    /* Demo 11-00 */        D_ID_11_00 = 33554536,
    /* Demo 11-01 */        D_ID_11_01 = 33554439,
    /* Demo 11-02 */        D_ID_11_02 = 33554440,
};