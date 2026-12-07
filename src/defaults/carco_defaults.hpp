#pragma once

#include <Z2DxDecoder.hpp>

struct Entry {
    uint64_t key{};
    std::string location, name;
};

struct Folder {
    std::string folderPath;
    std::vector<Entry> entries;
    bool limited{};
};

bool checkBaseTracksFolder(Folder& defaults_folder);

bool checkBaseTrackExists(std::string name, std::string folderpath);

bool checkCarcoDefaultsExist(ModContext*, void*);

bool createCarcoDefaults(Folder& defaults_folder);

uint32_t findFirstAudibleMs(Z2DxDecoder& decoder);

void setCarcoDefaults(ModContext*, void*);