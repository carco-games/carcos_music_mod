#include "config.hpp"
#include "mods/svc/log.hpp"
#include <cstdint>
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
    mods::log::debug("cvar name: {}", cvarDesc.name);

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
    {"Castle Town", g_musicEntries.generalAreaEntries.castleTown},
    {"Cave", g_musicEntries.generalAreaEntries.cave},
    {"Death Mountain", g_musicEntries.generalAreaEntries.deathMountain},
    {"Faron Woods", g_musicEntries.generalAreaEntries.faronWoods},
    {"Gerudo Desert", g_musicEntries.generalAreaEntries.gerudoDesert},
    {"Hidden Village", g_musicEntries.generalAreaEntries.hiddenVillage},
    {"Hyrule Field - Day", g_musicEntries.generalAreaEntries.hyruleFieldDay},
    {"Hyrule Field - Night", g_musicEntries.generalAreaEntries.hyruleFieldNight},
    {"Inside A House", g_musicEntries.generalAreaEntries.insideAHouse},
    {"Inside Death Mountain", g_musicEntries.generalAreaEntries.insideDeathMountain},
    {"Kakariko Graveyard", g_musicEntries.generalAreaEntries.kakarikoGraveyard},
    {"Kakariko Village", g_musicEntries.generalAreaEntries.kakarikoVillage},
    {"Kakariko Sanctuary", g_musicEntries.generalAreaEntries.kakarikoSanctuary},
    {"Lake Hylia", g_musicEntries.generalAreaEntries.lakeHylia},
    {"Lost Woods", g_musicEntries.generalAreaEntries.lostWoods},
    {"Malo Mart", g_musicEntries.generalAreaEntries.maloMart},
    {"Ordon Ranch", g_musicEntries.generalAreaEntries.ordonRanch},
    {"Ordon Village", g_musicEntries.generalAreaEntries.ordonVillage},
    {"Twilight", g_musicEntries.generalAreaEntries.twilight},
    {"Shop", g_musicEntries.generalAreaEntries.shop},
};

MusicEntry dungeonsRegistry[] = {
    {"Forest Temple", g_musicEntries.dungeonEntries.forestTemple},
    {"Goron Mines", g_musicEntries.dungeonEntries.goronMines},
    {"Lakebed Temple", g_musicEntries.dungeonEntries.lakebedTemple},
    {"Arbiter's Grounds", g_musicEntries.dungeonEntries.arbitersGrounds},
    {"Snowpeak Ruins", g_musicEntries.dungeonEntries.snowpeakRuins},
    {"Temple Of Time", g_musicEntries.dungeonEntries.templeOfTime},
    {"City In The Sky", g_musicEntries.dungeonEntries.cityInTheSky},
    {"Palace Of Twilight", g_musicEntries.dungeonEntries.palaceOfTwilight},
    {"Hyrule Castle", g_musicEntries.dungeonEntries.hyruleCastle},
};

struct BossMusicRegistry {
    const char* bossName;
    std::vector<BossMusicPhase> BossMusicEntries::* boss;
} bossRegistry[12] = {
    {"Diababa", &BossMusicEntries::diababa},
    {"Fyrus", &BossMusicEntries::fyrus},
    {"Morpheel", &BossMusicEntries::morpheel},
    {"Stallord", &BossMusicEntries::stallord},
    {"Blizzeta", &BossMusicEntries::blizzeta},
    {"Armogohma", &BossMusicEntries::armogohma},
    {"Argorok", &BossMusicEntries::argorok},
    {"Zant", &BossMusicEntries::zant},
    {"Puppet Zelda", &BossMusicEntries::puppetZelda},
    {"Ganon", &BossMusicEntries::ganon},
    {"Ganondorf Horseback", &BossMusicEntries::ganondorfHorseback},
    {"Ganondorf", &BossMusicEntries::ganondorf}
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

MusicEntryRegistry::Entry::Entry(MusicEntryConfigVars* cvars_p, const char* name, bool playOriginalTrack,
                                 std::string trackFilepath, float volume, int loopStartPosMs,
                                 int fadeInDurationMs, int fadeOutDurationMs) {
    this->cvars_p = cvars_p;
    this->name = name;
    this->playOriginalTrack = playOriginalTrack;
    this->trackFilepath = trackFilepath;
    this->volume = volume;
    this->loopStartPosMs = loopStartPosMs;
    this->fadeInDurationMs = fadeInDurationMs;
    this->fadeOutDurationMs = fadeOutDurationMs;
    this->nextTracks = {nullptr};
    this->playNextTrack = false;
}

MusicEntryRegistry::Entry buildDefaultEntry(const char* name, MusicEntryConfigVars* entryCvars) {
    return MusicEntryRegistry::Entry{
        entryCvars,
        name,
        get_bool_option(entryCvars->playOriginalTrack, true),
        get_str_option(entryCvars->trackFilepath, ""),
        get_float_option(entryCvars->volume, 1.0f),
        get_int_option(entryCvars->loopStartPosMs, 0),
        get_int_option(entryCvars->fadeInDurationMs, 0),
        get_int_option(entryCvars->fadeOutDurationMs, 0)
    };
}

ModResult MusicEntryRegistry::registerMusicEntries(ModError* error) {
    ModResult result{};

    for (auto& generalArea : generalAreasRegistry) {
        mods::log::debug("Registering: {}", generalArea.name);
        REGISTER_MUSIC_ENTRY(generalArea.name, generalArea.cvars);
    }
    for (auto& dungeonArea : dungeonsRegistry) {
        REGISTER_MUSIC_ENTRY(dungeonArea.name, dungeonArea.cvars);
    }
    for (auto& bossEntry : bossRegistry) {
        REGISTER_BOSS_ENTRY(bossEntry);
    }

    musicEntries = &g_musicEntries;

    // Map cvars to entryInterface
    int64_t idx = 0;
    for (auto* entryCvars : musicEntries->generalAreaEntries.getEntries()) {
        entryInterface.emplace_back(buildDefaultEntry(generalAreasRegistry[idx].name, entryCvars));
        idx++;
    }
    int64_t idx2 = 0;
    for (auto* entryCvars : musicEntries->dungeonEntries.getEntries()) {
        entryInterface.emplace_back(buildDefaultEntry(dungeonsRegistry[idx2].name, entryCvars));
        idx2++;
    }
    for (auto phases : musicEntries->bosses.getEntries()) {
        for (auto entryCvars : phases) {
            entryInterface.emplace_back(buildDefaultEntry(entryCvars.name, &entryCvars.cvars));
        }
    }

    return MOD_OK;
}

void MusicEntryRegistry::mapNextTracks() {
    assignNextTracks(TRACK_HYRULE_FIELD_DAY, TRACK_HYRULE_FIELD_NIGHT);
    assignNextTracks(TRACK_DIABABA_INTRO, TRACK_DIABABA_PHASE_1);
    assignNextTracks(TRACK_DIABABA_PHASE_1, TRACK_DIABABA_PHASE_2);
    assignNextTracks(TRACK_DIABABA_PHASE_2, {TRACK_DIABABA_VULN, TRACK_DIABABA_END});
    assignNextTracks(TRACK_DIABABA_OOK_APPEARS, TRACK_DIABABA_PHASE_2);
    assignNextTracks(TRACK_DIABABA_VULN, {TRACK_DIABABA_PHASE_2, TRACK_DIABABA_END});
    assignNextTracks(TRACK_FYRUS_INTRO, TRACK_FYRUS_PHASE_1);
    assignNextTracks(TRACK_FYRUS_PHASE_1, {TRACK_FYRUS_VULN, TRACK_FYRUS_END});
    assignNextTracks(TRACK_FYRUS_VULN, {TRACK_FYRUS_PHASE_1, TRACK_FYRUS_END});
    assignNextTracks(TRACK_MORPHEEL_INTRO_1, TRACK_MORPHEEL_PHASE_1);
    assignNextTracks(TRACK_MORPHEEL_PHASE_1, TRACK_MORPHEEL_INTRO_2);
    assignNextTracks(TRACK_MORPHEEL_INTRO_2, TRACK_MORPHEEL_PHASE_2);
    assignNextTracks(TRACK_MORPHEEL_PHASE_2, {TRACK_MORPHEEL_VULN, TRACK_MORPHEEL_END});
    assignNextTracks(TRACK_MORPHEEL_VULN, {TRACK_MORPHEEL_PHASE_2, TRACK_MORPHEEL_END});
    assignNextTracks(TRACK_STALLORD_INTRO_1, TRACK_STALLORD_PHASE_1);
    assignNextTracks(TRACK_STALLORD_PHASE_1, TRACK_STALLORD_INTRO_2);
    assignNextTracks(TRACK_STALLORD_INTRO_2, TRACK_STALLORD_PHASE_2);
    assignNextTracks(TRACK_STALLORD_PHASE_2, {TRACK_STALLORD_VULN, TRACK_STALLORD_END});
    assignNextTracks(TRACK_STALLORD_VULN, {TRACK_STALLORD_PHASE_2, TRACK_STALLORD_END});
    assignNextTracks(TRACK_BLIZZETA_INTRO, TRACK_BLIZZETA_PHASE_1);
    assignNextTracks(TRACK_BLIZZETA_PHASE_1, TRACK_BLIZZETA_PHASE_2);
    assignNextTracks(TRACK_BLIZZETA_PHASE_2, TRACK_BLIZZETA_END);
    assignNextTracks(TRACK_ARMOGOHMA_INTRO, TRACK_ARMOGOHMA_PHASE_1);
    assignNextTracks(TRACK_ARMOGOHMA_PHASE_1, {TRACK_ARMOGOHMA_VULN, TRACK_ARMOGOHMA_PHASE_2});
    assignNextTracks(TRACK_ARMOGOHMA_VULN, {TRACK_ARMOGOHMA_PHASE_1, TRACK_ARMOGOHMA_PHASE_2});
    assignNextTracks(TRACK_ARMOGOHMA_PHASE_2, TRACK_ARMOGOHMA_END);
    assignNextTracks(TRACK_ARGOROK_INTRO_1, TRACK_ARGOROK_PHASE_1);
    assignNextTracks(TRACK_ARGOROK_PHASE_1, TRACK_ARGOROK_INTRO_2);
    assignNextTracks(TRACK_ARGOROK_INTRO_2, TRACK_ARGOROK_PHASE_2);
    assignNextTracks(TRACK_ARGOROK_PHASE_2, {TRACK_ARGOROK_VULN, TRACK_ARGOROK_END});
    assignNextTracks(TRACK_ARGOROK_VULN, {TRACK_ARGOROK_PHASE_2, TRACK_ARGOROK_END});
    assignNextTracks(TRACK_ZANT_INTRO, TRACK_ZANT_PHASE_1);
    assignNextTracks(TRACK_ZANT_PHASE_1, TRACK_ZANT_PHASE_2);
    assignNextTracks(TRACK_ZANT_PHASE_2, TRACK_ZANT_PHASE_3);
    assignNextTracks(TRACK_ZANT_PHASE_3, TRACK_ZANT_PHASE_4);
    assignNextTracks(TRACK_PUPPET_ZELDA_INTRO, TRACK_PUPPET_ZELDA_PHASE_1);
    assignNextTracks(TRACK_GANON_INTRO, TRACK_GANON_PHASE_1);
    assignNextTracks(TRACK_GANON_PHASE_1, TRACK_GANON_WARP);
    assignNextTracks(TRACK_GANON_WARP, TRACK_GANON_PHASE_1);
    assignNextTracks(TRACK_GNDRF_PHASE_1, TRACK_GNDRF_DUEL);
    assignNextTracks(TRACK_GNDRF_DUEL, TRACK_GNDRF_PHASE_1);
}