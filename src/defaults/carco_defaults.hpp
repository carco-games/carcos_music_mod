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

static bool checkCarcoDefaultsFolder(Folder& defaults_folder);