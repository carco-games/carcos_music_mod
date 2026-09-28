#include "config.hpp"
#include "mods/svc/log.hpp"
#include <cstdint>
#include <type_traits>

IMPORT_SERVICE(ConfigService, svc_config);

namespace {

// Globals
ConfigHandler* g_self;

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
    {".playOriginal", true, &MusicEntryConfigVars::PlayOriginal},
    {".trackFilepath", "", &MusicEntryConfigVars::Filepath},
    {".volume", 1.0f, &MusicEntryConfigVars::Volume},
    {".loopStartPosMs", 0, &MusicEntryConfigVars::LoopStartPosMs},
    {".fadeInDurationMs", 0, &MusicEntryConfigVars::FadeInDurationMs},
    {".fadeOutDurationMs", 0, &MusicEntryConfigVars::FadeOutDurationMs},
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

#define REGISTER_MUSIC_ENTRY(entryName, cvars)                                      \
    result = register_music_entry(entryName, cvars, error);                         \
    if (result != MOD_OK) {                                                         \
        return mods::set_error(error, result, "Failed to register music entry");    \
    }

struct MusicEntry {
    const char* name;
    MusicEntryConfigVars& cvars;
};

#define GA_REGISTRY(cvarName, name)                     \
    {name, g_self->getGeneralAreaCvars()->cvarName},

MusicEntry generalAreasRegistry[] = {
    GENERAL_AREAS(GA_REGISTRY)
};

#define DUNGEONS_REGISTRY(cvarName, name)           \
    {name, g_self->getDungeonCvars()->cvarName},

MusicEntry dungeonsRegistry[] = {
    DUNGEONS(DUNGEONS_REGISTRY)
};

#define BOSS_REGISTRY(cvarName, name)           \
    {name, g_self->getBossCvars()->cvarName},

MusicEntry bossesRegistry[] = {
    BOSSES(BOSS_REGISTRY)
};

#define REGISTER_BOSS_ENTRY(bossEntry)                          \
    for (auto& phase : g_musicEntries.bosses.*bossEntry.boss) { \
        std::string entryName =                                 \
            std::string(bossEntry.bossName) + "." + phase.name; \
        REGISTER_MUSIC_ENTRY(entryName.c_str(), phase.cvars);   \
    }

ConfigHandler::Entry::Entry(MusicEntryConfigVars* cvars_p, const char* name, bool playOriginalTrack,
                                 std::string trackFilepath, float volume, int loopStartPosMs,
                                 int fadeInDurationMs, int fadeOutDurationMs, const char* baseName = "") {
    this->cvars_p = cvars_p;
    this->name = name;
    this->baseName = baseName;
    this->playOriginalTrack = playOriginalTrack;
    this->trackFilepath = trackFilepath;
    this->volume = volume;
    this->loopStartPosMs = loopStartPosMs;
    this->fadeInDurationMs = fadeInDurationMs;
    this->fadeOutDurationMs = fadeOutDurationMs;
    this->nextTracks = {nullptr};
    this->playNextTrack = false;
}

ConfigHandler::Entry buildDefaultEntry(const char* name, MusicEntryConfigVars* entryCvars, const char* baseName = "") {
    return ConfigHandler::Entry{
        entryCvars,
        name,
        get_bool_option(entryCvars->PlayOriginal, true),
        get_str_option(entryCvars->Filepath, ""),
        get_float_option(entryCvars->Volume, 1.0f),
        get_int_option(entryCvars->LoopStartPosMs, 0),
        get_int_option(entryCvars->FadeInDurationMs, 0),
        get_int_option(entryCvars->FadeOutDurationMs, 0),
        baseName
    };
}

ConfigHandler::ConfigHandler() {
    g_self = this;
}

ModResult ConfigHandler::initialize(ModError* error) {
    ModResult result;

    for (auto& generalArea : generalAreasRegistry) {
        REGISTER_MUSIC_ENTRY(generalArea.name, generalArea.cvars);
    }
    for (auto& dungeonArea : dungeonsRegistry) {
        REGISTER_MUSIC_ENTRY(dungeonArea.name, dungeonArea.cvars);
    }
    for (auto& boss : bossesRegistry) {
        REGISTER_MUSIC_ENTRY(boss.name, boss.cvars);
    }

    return result;
}