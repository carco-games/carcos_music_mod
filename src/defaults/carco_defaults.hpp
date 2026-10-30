#pragma once

#include "../audio/audio_handler.hpp"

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

bool checkCarcoDefaultsFolder();

bool checkCarcoDefaultsExist();

bool createCarcoDefaults(Folder& defaults_folder);

uint32_t findFirstAudibleMs(Decoder& decoder);

void initializeDefaults(AudioHandler* audio_handler);