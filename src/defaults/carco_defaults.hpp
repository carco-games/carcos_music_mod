#pragma once

#include "../audio/audio_handler.hpp"

class ConfigHandler;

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

bool checkCarcoDefaultsExist();

bool createCarcoDefaults(Folder& defaults_folder);

uint32_t findFirstAudibleMs(Decoder& decoder);

void setCarcoDefaults(ConfigHandler* config_handler);