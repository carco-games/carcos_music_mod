#pragma once

#include <Z2DxDecoder.hpp>
#include <atomic>
#include <thread>

struct Entry {
    uint64_t key{};
    std::string location, name;
};

struct Folder {
    std::string folderPath;
    std::vector<Entry> entries;
    bool limited{};
};

enum CarcoDefaultsStatus {
    /* 0x0 */ STANDBY,
    /* 0x1 */ COLLECT_BASES,
    /* 0x2 */ COLLECTING_BASES,
    /* 0x3 */ BEGIN_BASES_TRIM,
    /* 0x4 */ TRIMMING_BASES,
    /* 0x5 */ BEGIN_PROCESSING_EDITS,
    /* 0x6 */ WORK_THREAD,
    /* 0x6 */ REQUEST_OPEN,
    /* 0x8 */ REQUEST_READ,
    /* 0x9 */ REQUEST_FULFILLED,
    /* 0xA */ REQUEST_AST_OPEN,
    /* 0xB */ REQUEST_AST_READ,
    /* 0xC */ AST_LOAD_SUCCESS,
    /* 0xD */ FINISHED,
    /* 0xE */ FAILED
};

bool checkBaseTracksFolder(Folder& defaults_folder);

bool checkBaseTrackExists(std::string name, std::string folderpath);

bool checkCarcoDefaultsExist(ModContext*, void*);

void prepareCarcoDefaults(Folder& defaults_folder);

uint32_t findFirstAudibleMs(Z2DxDecoder& decoder);

void setCarcoDefaults(ModContext*, void*);

extern std::atomic<CarcoDefaultsStatus> g_carcoDefaultsStatus;

void Z2DxCarcoDefaultsCallback();