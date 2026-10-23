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
    std::string name;
    uint32_t sampleRate{};
    uint32_t channels{};
    uint32_t startMs{};
    uint32_t endMs{};
    std::vector<float> samples;
};

bool checkCarcoDefaultsFolder(Folder& defaults_folder);

ModResult createCarcoDefaults(Folder& defaults_folder);

uint32_t findFirstAudibleMs(Decoder& decoder);