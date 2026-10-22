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

struct AstFile {
    std::string name;
    std::vector<std::byte> data;
};

bool checkCarcoDefaultsFolder(Folder& defaults_folder);

ModResult createCarcoDefaults(Folder& defaults_folder);

uint32_t findFirstAudibleMs(AudioHandler::Decoder& decoder);