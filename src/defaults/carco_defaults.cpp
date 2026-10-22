#include "carco_defaults.hpp"

static std::string requiredFileNames[] = {
    "Armogohma", "Blizzeta", "Diababa", "Faron_Light_Spirit", "Faron_Woods",
    "Fyrus", "Ganon", "Ganondorf", "Gerudo_Desert", "Hidden_Village",
    "History_Of_Light_And_Shadow", "Hyrule_Castle", "Ilia",
    "Into_The_Twilight", "Kakariko_Village", "Lake_Hylia", "Midna",
    "Midnas_Lament", "Morpheel", "Ook", "Opening_Demo", "Puppet_Zelda",
    "Ralis",
};

static bool checkCarcoDefaultsFolder(Folder& defaults_folder) {
    for (const auto& requiredFileName : requiredFileNames) {
        bool fileFound = std::any_of(
            defaults_folder.entries.begin(),
            defaults_folder.entries.end(),
            [&requiredFileName](const auto& file) {
                return std::filesystem::path(file.location).stem() == requiredFileName;
            }
        );

        if (!fileFound) {
            return false;
        }
    }

    return true;
}