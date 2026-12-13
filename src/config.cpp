#include "config.hpp"
#include "mods/svc/log.hpp"
#include <cstdint>
#include <type_traits>

IMPORT_SERVICE(ConfigService, svc_config);
IMPORT_SERVICE(FileService, svc_file);

static Config g_config;

template <typename T>
static ModResult register_cvar(const char* name, T defaultValue, ConfigVarHandle& handle, ModError* error) {
    ConfigVarDesc cvarDesc = CONFIG_VAR_DESC_INIT;
    cvarDesc.name = name;
    if constexpr (std::is_same_v<T, bool>) {
        cvarDesc.type = CONFIG_VAR_BOOL;
        cvarDesc.default_bool = defaultValue;
    } else if constexpr (std::is_same_v<T, int64_t>) {
        cvarDesc.type = CONFIG_VAR_INT;
        cvarDesc.default_int = defaultValue;
    } else if constexpr (std::is_same_v<T, std::string>) {
        cvarDesc.type = CONFIG_VAR_STRING;
        cvarDesc.default_string = defaultValue.c_str();
    } else if constexpr (std::is_same_v<T, float>) {
        cvarDesc.type = CONFIG_VAR_FLOAT;
        cvarDesc.default_float = defaultValue;
    }

    if (svc_config->register_var(mod_ctx, &cvarDesc, &handle) != MOD_OK) {
        return mods::set_error(error, MOD_ERROR, "failed to register cvar option");
    }
    return MOD_OK;
}

std::string constructCvarName(const std::string& name, std::string suffix) {
    std::string result;

    for (char c : name) {
        if (c != ' ' && c != '-') {
            result += c;
        }
    }

    result += suffix;
    return result;
}

void storeBaseTracks(ModContext*, const FileEntry* entry, void* data) {
    if (!entry || entry->is_directory || !entry->name || !entry->location ||
        !supported_name(entry->name)) {
        return;
    }

    auto& folder = *static_cast<Folder*>(data);
    if (folder.entries.size() == 256) {
        folder.limited = true;
        return;
    }

    folder.entries.push_back({0, entry->location, entry->name});
}

ModResult Config::registerCvars(ModError* error) {
    ModResult result;
    for (auto& group : configGroups) {
        for (auto& trackConfig : group->getTrackConfigs()) {
            std::string name = trackConfig.getName();

            // Clean cvar name
            name.erase(std::remove(name.begin(), name.end(), '\''), name.end());
            name.erase(std::remove(name.begin(), name.end(), '?'), name.end());
            name.erase(std::remove(name.begin(), name.end(), '('), name.end());
            name.erase(std::remove(name.begin(), name.end(), ')'), name.end());
            name.erase(std::remove(name.begin(), name.end(), '&'), name.end());

            std::string cvarName = constructCvarName(name, "PlayOriginal");
            result = register_cvar<bool>(cvarName.c_str(), true, trackConfig.getPlayOriginal().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register PlayOriginal");
            }

            cvarName = constructCvarName(name, "DuckOriginal");
            result = register_cvar<bool>(cvarName.c_str(), true, trackConfig.getDuckOriginal().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register DuckOriginal");
            }

            cvarName = constructCvarName(name, "Filepath");
            result = register_cvar<std::string>(cvarName.c_str(), "", trackConfig.getFilepath().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register Filepath");
            }

            cvarName = constructCvarName(name, "Volume");
            result = register_cvar<int64_t>(cvarName.c_str(), 70, trackConfig.getVolume().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register Volume");
            }

            cvarName = constructCvarName(name, "ShouldLoop");
            result = register_cvar<bool>(cvarName.c_str(), false, trackConfig.getShouldLoop().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register ShouldLoop");
            }

            cvarName = constructCvarName(name, "LoopStartPosMs");
            result = register_cvar<int64_t>(cvarName.c_str(), 0, trackConfig.getLoopStartPosMs().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register LoopStartPosMs");
            }

            cvarName = constructCvarName(name, "FadeInDurationMs");
            result = register_cvar<int64_t>(cvarName.c_str(), 0, trackConfig.getFadeInDurationMs().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register FadeInDurationMs");
            }

            cvarName = constructCvarName(name, "FadeOutDurationMs");
            result = register_cvar<int64_t>(cvarName.c_str(), 0, trackConfig.getFadeOutDurationMs().getCvar(), error);
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to register FadeOutDurationMs");
            }
        }
    }

    result = register_cvar<std::string>("baseTracksFolderPath", "", baseTracksFolderPath, error);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register baseTracksFolderPath");
    }

    if (getBaseTracksFolderPath() != "") {
        check(svc_file->list(mod_ctx, getBaseTracksFolderPath().c_str(), storeBaseTracks, &baseTracksFolder), "Reading base tracks folder");
        baseTracksFolder.folderPath = getBaseTracksFolderPath();
    }

    return result;
}

Config& Z2DxGetConfig() { return g_config; }

TrackConfig& Z2DxGetTrackConfig(int64_t type, int64_t id) {
    return Z2DxGetConfig().getTrackConfig(type, id);
}

bool Z2DxGetPlayOriginal(TrackConfig& trackConfig) {
    return trackConfig.getPlayOriginal().value();
}

bool Z2DxGetDuckOriginal(TrackConfig& trackConfig) {
    return trackConfig.getDuckOriginal().value();
}

std::string Z2DxGetFilepath(TrackConfig& trackConfig) {
    return trackConfig.getFilepath().value();
}

int64_t Z2DxGetVolume(TrackConfig& trackConfig) {
    return trackConfig.getVolume().value();
}

bool Z2DxGetShouldLoop(TrackConfig& trackConfig) {
    return trackConfig.getShouldLoop().value();
}

int64_t Z2DxGetLoopStartPosMs(TrackConfig& trackConfig) {
    return trackConfig.getLoopStartPosMs().value();
}

int64_t Z2DxGetFadeInDurationMs(TrackConfig& trackConfig) {
    return trackConfig.getFadeInDurationMs().value();
}

int64_t Z2DxGetFadeOutDurationMs(TrackConfig& trackConfig) {
    return trackConfig.getFadeOutDurationMs().value();
}

Folder& Z2DxGetBaseTracksFolder() {
    return Z2DxGetConfig().getBaseTracksFolder();
}

void Z2DxSetBaseTracksFolder(Folder folder) {
    Z2DxGetConfig().setBaseTracksFolder(folder);
}