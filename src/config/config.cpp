#include "config.hpp"
#include <type_traits>

IMPORT_SERVICE(ConfigService, svc_config);

namespace {

// Globals
static MusicEntries g_musicEntries;

// ConfigVar Value Getters
bool get_bool_option(ConfigVarHandle handle, bool fallback) {
    bool value = fallback;
    if (handle == 0 || svc_config->get_bool(mod_ctx, handle, &value) != MOD_OK) {
        return fallback;
    }
    return value;
}

std::string get_str_option(ConfigVarHandle handle, const std::string& fallback) {
    std::string value{};
    size_t outLength{};
    svc_config->get_string(mod_ctx, handle, NULL, 0, &outLength);
    value.resize(outLength);
    if (handle == 0 || svc_config->get_string(
                           mod_ctx, handle, value.data(), value.size() + 1, &outLength) != MOD_OK)
    {
        return fallback;
    }
    return value;
}

float get_float_option(ConfigVarHandle handle, float fallback) {
    double value = fallback;
    if (handle == 0 || svc_config->get_float(mod_ctx, handle, &value) != MOD_OK) {
        return fallback;
    }
    return value;
}

int get_int_option(ConfigVarHandle handle, int64_t fallback) {
    int64_t value = fallback;
    if (handle == 0 || svc_config->get_int(mod_ctx, handle, &value) != MOD_OK) {
        return fallback;
    }
    return value;
}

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
    {"castleTown", g_musicEntries.generalAreaEntries.castleTown},
    {"cave", g_musicEntries.generalAreaEntries.cave},
    {"deathMountain", g_musicEntries.generalAreaEntries.deathMountain},
    {"faronWoods", g_musicEntries.generalAreaEntries.faronWoods},
    {"gerudoDesert", g_musicEntries.generalAreaEntries.gerudoDesert},
    {"hiddenVillage", g_musicEntries.generalAreaEntries.hiddenVillage},
    {"hyruleFieldDay", g_musicEntries.generalAreaEntries.hyruleFieldDay},
    {"hyruleFieldNight", g_musicEntries.generalAreaEntries.hyruleFieldNight},
    {"insideAHouse", g_musicEntries.generalAreaEntries.insideAHouse},
    {"insideDeathMountain", g_musicEntries.generalAreaEntries.insideDeathMountain},
    {"kakarikoGraveyard", g_musicEntries.generalAreaEntries.kakarikoGraveyard},
    {"kakarikoVillage", g_musicEntries.generalAreaEntries.kakarikoVillage},
    {"kakarikoSanctuary", g_musicEntries.generalAreaEntries.kakarikoSanctuary},
    {"lakeHylia", g_musicEntries.generalAreaEntries.lakeHylia},
    {"maloMart", g_musicEntries.generalAreaEntries.maloMart},
    {"ordonRanch", g_musicEntries.generalAreaEntries.ordonRanch},
    {"ordonVillage", g_musicEntries.generalAreaEntries.ordonVillage},
    {"twilight", g_musicEntries.generalAreaEntries.twilight},
    {"twilightRealm", g_musicEntries.generalAreaEntries.twilightRealm},
    {"shop", g_musicEntries.generalAreaEntries.shop},
};

MusicEntry dungeonsRegistry[] = {
    {"forestTemple", g_musicEntries.dungeonEntries.forestTemple},
    {"goronMines", g_musicEntries.dungeonEntries.goronMines},
    {"lakebedTemple", g_musicEntries.dungeonEntries.lakebedTemple},
    {"arbitersGrounds", g_musicEntries.dungeonEntries.arbitersGrounds},
    {"snowpeakRuins", g_musicEntries.dungeonEntries.snowpeakRuins},
    {"templeOfTime", g_musicEntries.dungeonEntries.templeOfTime},
    {"cityInTheSky", g_musicEntries.dungeonEntries.cityInTheSky},
    {"palaceOfTwilight", g_musicEntries.dungeonEntries.palaceOfTwilight},
    {"hyruleCastle", g_musicEntries.dungeonEntries.hyruleCastle},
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
    for (auto& dungeonArea : dungeonsRegistry) {
        REGISTER_MUSIC_ENTRY(dungeonArea.name, dungeonArea.cvars);
    }
    for (auto& bossEntry : bossRegistry) {
        REGISTER_BOSS_ENTRY(bossEntry);
    }

    musicEntries = g_musicEntries;

    // Map cvars to entryInterface
    for (auto* entry : musicEntries.generalAreaEntries.getEntries()) {
        int idx = 0;
        entryInterface.emplace_back(Entry{
            generalAreasRegistry[idx].name,
            get_bool_option(entry->playOriginalTrack, true),
            get_str_option(entry->trackFilepath, ""),
            get_float_option(entry->volume, 1.0f),
            get_int_option(entry->loopStartPosMs, 0),
            get_int_option(entry->fadeInDurationMs, 0),
            get_int_option(entry->fadeOutDurationMs, 0),
            nullptr
        });
        idx++;
    }
    for (auto* entry : musicEntries.generalAreaEntries.getEntries()) {
        int idx = 0;
        entryInterface.emplace_back(Entry{
            dungeonsRegistry[idx].name,
            get_bool_option(entry->playOriginalTrack, true),
            get_str_option(entry->trackFilepath, ""),
            get_float_option(entry->volume, 1.0f),
            get_int_option(entry->loopStartPosMs, 0),
            get_int_option(entry->fadeInDurationMs, 0),
            get_int_option(entry->fadeOutDurationMs, 0),
            nullptr
        });
        idx++;
    }
    for (auto* entry : musicEntries.bosses.getEntries()) {
        for (auto& phase : *entry) {
            entryInterface.emplace_back(Entry{
                phase.name,
                get_bool_option(phase.cvars.playOriginalTrack, true),
                get_str_option(phase.cvars.trackFilepath, ""),
                get_float_option(phase.cvars.volume, 1.0f),
                get_int_option(phase.cvars.loopStartPosMs, 0),
                get_int_option(phase.cvars.fadeInDurationMs, 0),
                get_int_option(phase.cvars.fadeOutDurationMs, 0),
                nullptr
            });
        }
    }

    return MOD_OK;
}