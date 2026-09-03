#include "config.hpp"
#include <type_traits>

IMPORT_SERVICE(ConfigService, svc_config);

namespace {

// Globals
static Entries g_musicEntries;

template <typename T>
bool registration_helper(
    const char* baseName, const char* cvarSuffix, T defaultValue, ConfigVarHandle& output
) {
    std::string baseNameStr = baseName;
    ConfigVarDesc cvarDesc = CONFIG_VAR_DESC_INIT;
    std::string cvarName = baseNameStr + cvarSuffix;
    cvarDesc.name = cvarName.c_str();
    if constexpr (std::is_same_v<T, bool>) {
        cvarDesc.type = CONFIG_VAR_BOOL;
        cvarDesc.default_bool = defaultValue;
    } else if constexpr (std::is_same_v<T, const char*>) {
        cvarDesc.type = CONFIG_VAR_STRING;
        cvarDesc.default_string = defaultValue;
    } else if constexpr (std::is_same_v<T, float>) {
        cvarDesc.type = CONFIG_VAR_FLOAT;
        cvarDesc.default_float = defaultValue;
    } else if constexpr (std::is_same_v<T, int>) {
        cvarDesc.type = CONFIG_VAR_INT;
        cvarDesc.default_int = defaultValue;
    }

    return svc_config->register_var(mod_ctx, &cvarDesc, &output) != MOD_OK;
}

struct MusicEntryCvar {
    const char* suffix;
    std::variant<bool, const char*, float, int> defaultValue;
    ConfigVarHandle MusicEntryConfigVars::* output;

    template <typename T>
    MusicEntryCvar(
        const char* suffix,
        T defaultValue,
        ConfigVarHandle MusicEntryConfigVars::* output
    )
        : suffix(suffix),
          defaultValue(defaultValue),
          output(output) {}
};

static MusicEntryCvar musicEntryParts[] = {
    {".playOriginal", true, &MusicEntryConfigVars::playOriginalTrack},
    {".trackFilepath", "", &MusicEntryConfigVars::trackFilepath},
    {".volume", 1.0f, &MusicEntryConfigVars::volume},
    {".loopStartPosMs", 0, &MusicEntryConfigVars::loopStartPosMs},
    {".fadeInDurationMs", 0, &MusicEntryConfigVars::fadeInDurationMs},
    {".fadeOutDurationMs", 0, &MusicEntryConfigVars::fadeOutDurationMs},
};

ModResult register_music_entry(const char* baseName, MusicEntryConfigVars& outEntry, ModError* error) {
    for (auto& part : musicEntryParts) {
        ConfigVarHandle& output = outEntry.*part.output;

        std::visit(
            [&](auto&& defaultValue) {
                if (registration_helper(baseName, part.suffix, defaultValue, output)) {
                    return mods::set_error(error, MOD_ERROR, "Failed to register cvar");
                }
            },
            part.defaultValue
        );
    }

    return MOD_OK;
}

}

#define REGISTER_MUSIC_ENTRY(entryName, cvars)                  \
    result = register_music_entry(entryName, cvars, error);     \
    if (result != MOD_OK) {                                     \
        return result;                                          \
    }

struct MusicEntry {
    const char* name;
    MusicEntryConfigVars& cvars;
};

MusicEntry generalAreasRegistry[] = {
    {"castleTown", g_musicEntries.generalAreas.castleTown},
    {"cave", g_musicEntries.generalAreas.cave},
    {"deathMountain", g_musicEntries.generalAreas.deathMountain},
    {"faronWoods", g_musicEntries.generalAreas.faronWoods},
    {"gerudoDesert", g_musicEntries.generalAreas.gerudoDesert},
    {"hiddenVillage", g_musicEntries.generalAreas.hiddenVillage},
    {"hyruleFieldDay", g_musicEntries.generalAreas.hyruleFieldDay},
    {"hyruleFieldNight", g_musicEntries.generalAreas.hyruleFieldNight},
    {"insideAHouse", g_musicEntries.generalAreas.insideAHouse},
    {"insideDeathMountain", g_musicEntries.generalAreas.insideDeathMountain},
    {"kakarikoGraveyard", g_musicEntries.generalAreas.kakarikoGraveyard},
    {"kakarikoVillage", g_musicEntries.generalAreas.kakarikoVillage},
    {"kakarikoSanctuary", g_musicEntries.generalAreas.kakarikoSanctuary},
    {"lakeHylia", g_musicEntries.generalAreas.lakeHylia},
    {"maloMart", g_musicEntries.generalAreas.maloMart},
    {"ordonRanch", g_musicEntries.generalAreas.ordonRanch},
    {"ordonVillage", g_musicEntries.generalAreas.ordonVillage},
    {"twilight", g_musicEntries.generalAreas.twilight},
    {"twilightRealm", g_musicEntries.generalAreas.twilightRealm},
    {"shop", g_musicEntries.generalAreas.shop},
};

struct BossMusicRegistry {
    const char* bossName;
    std::vector<BossMusicPhase> BossMusicEntries::* boss;
} bossRegistry[12] = {
    {"diababa", &BossMusicEntries::diababa},
    {"fyrus", &BossMusicEntries::fyrus},
    {"morpheel", &BossMusicEntries::morpheel},
    {"stallord", &BossMusicEntries::stallord},
    {"blizzeta", &BossMusicEntries::blizzeta},
    {"armogohma", &BossMusicEntries::armogohma},
    {"argorok", &BossMusicEntries::argorok},
    {"zant", &BossMusicEntries::zant},
    {"puppetZelda", &BossMusicEntries::puppetZelda},
    {"ganon", &BossMusicEntries::ganon},
    {"ganondorfHorseback", &BossMusicEntries::ganondorfHorseback},
    {"ganondorf", &BossMusicEntries::ganondorf}
};

#define REGISTER_BOSS_ENTRY(bossEntry)                      \
    for (auto& phase :                                      \
         g_musicEntries.bosses.*bossEntry.boss) {           \
        std::string entryName =                             \
            std::string(bossEntry.bossName) +               \
            "." + phase.name;                               \
        REGISTER_MUSIC_ENTRY(                               \
            entryName.c_str(),                              \
            phase.cvars                                     \
        );                                                  \
    }

ModResult MusicEntryRegistry::registerMusicEntries(ModError* error) {
    ModResult result{};

    for (auto& generalArea : generalAreasRegistry) {
        REGISTER_MUSIC_ENTRY(generalArea.name, generalArea.cvars);
    }

    for (auto& bossEntry : bossRegistry) {
        REGISTER_BOSS_ENTRY(bossEntry);
    }

    return MOD_OK;
}