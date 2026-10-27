#include "ui.hpp"
#include "../config/config.hpp"
#include "../audio/audio_handler.hpp"
#include "../defaults/carco_defaults.hpp"
#include <mods/svc/file.hpp>

IMPORT_SERVICE(UiService, svc_ui);

// Globals
UiHandler* g_ui;
UiWindowHandle g_mainMusicMenu;
UiWindowHandle g_musicPlayer;
UiWindowHandle g_carcoDefaults;
constexpr size_t queueLimit{256};

ModResult add_control(UiElementHandle pane, const UiControlDesc& desc) {
    return svc_ui->pane_add_control(mod_ctx, pane, &desc, nullptr);
}

bool g_picking = false;

std::string display_name(const char* selected) {
    std::array<char, 1024> name{};
    AudioHandler::check(svc_file->display_name(mod_ctx, selected, name.data(), name.size()), "Reading file name");
    return name.data();
}

std::string last_file_location;
void load_track(const char* filepath) {
    AudioHandler::check(svc_file->check(mod_ctx, filepath),
        "Accessing music (select it again if permission was revoked)");
    FileStreamHandle file{};
    AudioHandler::check(svc_file->open(mod_ctx, filepath, FILE_OPEN_READ, &file), "Opening file");
    uint64_t size{};
    const auto sizeResult = svc_file->size(mod_ctx, file, &size);
    svc_file->close(mod_ctx, file);
    AudioHandler::check(sizeResult, "Reading file size");
    if (!size || size > 256u * 1024u * 1024u) {
        throw std::runtime_error{"Choose a nonempty music file smaller than 256 MiB."};
    }

    last_file_location = std::string(filepath);
}

void picked_file(ModContext*, ModResult result, const char* const* locations, uint32_t count, const char* error, void* data) {
    g_picking = false;

    if (result == MOD_UNAVAILABLE) {
        return;
    }

    try {
        if (result != MOD_OK || !count || !locations || !locations[0]) {
            throw std::runtime_error{error && *error ? error : "Could not select a file."};
        }

        load_track(locations[0]);
    } catch (const std::exception& exception) {
        mods::log::debug("Error picking file");
    }
}

void choose_file(ModContext*, void* data) {
    FilePickOptions options = FILE_PICK_OPTIONS_INIT;
    options.default_location = last_file_location.empty() ? nullptr : last_file_location.c_str();
    svc_file->pick_file(mod_ctx, &options, picked_file, data);
    g_picking = true;
}

bool disabled(ModContext*, void* data) {
    return g_picking;
}

ModResult add_setting(UiElementHandle pane, const char* label, ConfigVarHandle cvar, const char* help,
                      UiControlKind kind, int64_t min = 0, int64_t max = 10000000 /* might need to change this*/,
                      int64_t trackID = 0) {
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = kind;
    control.label = label;
    control.help_rml = help;
    control.binding = UI_BINDING_CONFIG_VAR;
    control.config_var = cvar;
    control.min = min;
    control.max = max;

    // Load audio track filepath
    if (kind == UI_CONTROL_FILE_PICKER) {
        control.user_data = reinterpret_cast<void*>(trackID);
        control.on_pressed = choose_file;
        control.is_disabled = disabled;
    }

    return add_control(pane, control);
}

struct TrackUserData {
    int64_t trackId;
    int64_t trackType;
};

ModResult build_track_group(ModContext*, UiElementHandle pane, void* user_data, ModError* error) {
    mods::log::debug("building group");
    ModResult result;
    TrackUserData* data = reinterpret_cast<TrackUserData*>(user_data);
    Track* track;
    switch (data->trackType) {
        case 0:
            track = g_ui->getConfigHandler()->getGeneralAreaTrack(data->trackId);
            break;

        case 1:
            track = g_ui->getConfigHandler()->getDungeonTrack(data->trackId);
            break;

        case 2:
            track = g_ui->getConfigHandler()->getBossTrack(data->trackId);
            break;
    }
    result = add_setting(pane, "Play Original", track->getPlayOriginalCvar(),
                         "Toggles track to play", UI_CONTROL_TOGGLE);
    if (result == MOD_OK) {
        result = add_setting(pane, "Custom Track Filepath", track->getFilepathCvar(),
                             "Filepath to custom song file", UI_CONTROL_FILE_PICKER);
    }
    if (result == MOD_OK) {
        result = add_setting(pane, "Volume", track->getVolumeCvar(),
                             "Song volume", UI_CONTROL_NUMBER, 0, 100);
    }
    if (result == MOD_OK) {
        result = add_setting(pane, "Loop Start Pos (Ms)", track->getLoopStartPosMsCvar(),
                             "Position for loops to start at", UI_CONTROL_NUMBER);
    }
    if (result == MOD_OK) {
        result = add_setting(pane, "Fade-In Duration (Ms)", track->getFadeInDurationMsCvar(),
                             "How long fade-in will last", UI_CONTROL_NUMBER);
    }
    if (result == MOD_OK) {
        result = add_setting(pane, "Fade-Out Duration (Ms)", track->getFadeOutDurationMsCvar(),
                             "How long fade-out will last", UI_CONTROL_NUMBER);
    }

    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register music entry settings");
    }

    return result;
}

std::vector<std::string> g_sectionBossNamesAdded;

ModResult add_track_options(UiElementHandle group_pane, UiElementHandle options_pane, Track* track, ModError* error) {
    ModResult result;
    if (track->isBossTrack) {
        // Get boss section name
        std::string bossName = track->name;
        size_t hyphen_pos = bossName.find(" - ");
        if (hyphen_pos != std::string::npos) {
            bossName = bossName.substr(0, hyphen_pos);
        }
        
        // Check that boss section name has not already been used as a section label
        if (std::find(g_sectionBossNamesAdded.begin(), g_sectionBossNamesAdded.end(), bossName) == g_sectionBossNamesAdded.end()) {
            result = svc_ui->pane_add_section(mod_ctx, group_pane, bossName.c_str());
            if (result != MOD_OK) {
                return mods::set_error(error, result, "Failed to add section header");
            }
            g_sectionBossNamesAdded.emplace_back(bossName);
        }
    } else {
        result = svc_ui->pane_add_section(mod_ctx, group_pane, track->name.c_str());
        if (result != MOD_OK) {
            return mods::set_error(error, result, "Failed to add section header");
        }
    }

    UiGroupDesc group = UI_GROUP_DESC_INIT;
    group.label = track->name.c_str();
    TrackUserData* data = new TrackUserData{track->trackID, track->trackType};
    group.user_data = reinterpret_cast<void*>(data);
    group.build = build_track_group;
    return svc_ui->pane_add_group(mod_ctx, group_pane, options_pane, &group, nullptr);
}

#define ADD_GA_SECTION(cvarName, name, trackID)                         \
    result = add_track_options(left, right,                             \
        g_ui->getConfigHandler()->getGeneralAreaTrack(trackID), error);

ModResult buildAreasTab(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    ModResult result;

    GENERAL_AREAS(ADD_GA_SECTION);

    return result;
}

#define ADD_DUNG_SECTION(cvarName, name, trackID)                   \
    result = add_track_options(left, right,                         \
        g_ui->getConfigHandler()->getDungeonTrack(trackID), error);

ModResult buildDungeonsTab(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    ModResult result;

    DUNGEONS(ADD_DUNG_SECTION);

    return result;
}

#define ADD_BOSS_SECTION(cvarName, name, trackID)                   \
    result = add_track_options(left, right,                         \
        g_ui->getConfigHandler()->getBossTrack(trackID), error);

ModResult buildBossesTab(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    ModResult result;

    BOSSES(ADD_BOSS_SECTION);

    return result;
}

ModResult buildCutscenesTab(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {

    return MOD_OK;
}

ModResult buildMiscTab(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {

    return MOD_OK;
}

bool supported_name(const std::string& name) {
    const auto dot = name.rfind('.');
    if (dot == std::string::npos) {
        return false;
    }
    auto extension = name.substr(dot + 1);
    for (auto& character : extension) {
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    }
    return extension == "mp3" || extension == "ogg" || extension == "oga" || extension == "flac" ||
           extension == "wav";
}

void listed(ModContext*, const FileEntry* entry, void* data) {
    if (!entry || entry->is_directory || !entry->name || !entry->location ||
        !supported_name(entry->name))
    {
        return;
    }
    auto& folder = *static_cast<Folder*>(data);
    if (folder.entries.size() == queueLimit) {
        folder.limited = true;
        return;
    }
    // Entry locations may be platform permission tokens. Copy them without constructing paths.
    folder.entries.push_back({0, entry->location, entry->name});
}

Folder g_carcoDefaultsFolder;

struct FolderEntries {
    std::vector<Entry> entries;
    bool limited{};
};

void picked_folder(ModContext*, ModResult result, const char* const* locations, uint32_t count, const char* error, void* data) {
    Folder folder{};
    bool limited{};
    AudioHandler::check(svc_file->list(mod_ctx, locations[0], listed, &folder), "Reading folder");
    std::sort(folder.entries.begin(), folder.entries.end(),
        [](const Entry& a, const Entry& b) { return a.name < b.name; });
    folder.folderPath = std::string(locations[0]);
    g_carcoDefaultsFolder = folder;
    last_file_location = folder.folderPath;
    if (checkCarcoDefaultsFolder(g_carcoDefaultsFolder)) {
        // Send success toast
        createCarcoDefaults(g_carcoDefaultsFolder);
    } else {
        mods::log::debug("Missing Defaults");
        // Send toast warning that not all needed audio tracks for Carco defaults are present
    }
    g_picking = false;
}

void choose_folder(ModContext*, void*) {
    FilePickOptions options = FILE_PICK_OPTIONS_INIT;
    // mods::file::pick_folder
    // options.filters = 
    // options.default_location = last_file_location.empty() ? nullptr : last_file_location.c_str();
    auto* data = reinterpret_cast<void*>(static_cast<uintptr_t>(2));
    svc_file->pick_folder(mod_ctx, &options, picked_folder, data);
    g_picking = true;
}

ModResult addCarcoDefaultsFolder(UiElementHandle pane) {
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Carco Defaults Folder";
    control.help_rml = "Path to folder containing required audio files for Carco Defaults";
    // control.binding = UI_BINDING_CONFIG_VAR;
    // control.config_var = g_ui->getConfigHandler()->getCarcoDefaultsFolderPathCvar();
    control.on_pressed = choose_folder;
    control.is_disabled = disabled;
    return add_control(pane, control);
}

void load_ast_file(const char* filepath) {
    mods::log::debug("Loading AST file");
    AudioHandler::check(svc_file->check(mod_ctx, filepath), "Accessing AST File");
    g_ui->getAudioHandler()->testAstDecoding(std::string(filepath));
}

void picked_ast_file(ModContext*, ModResult result, const char* const* locations, uint32_t count, const char* error, void* data) {
    mods::log::debug("Picked AST file");
    g_picking = false;

    if (result == MOD_UNAVAILABLE) {
        return;
    }

    try {
        if (result != MOD_OK || !count || !locations || !locations[0]) {
            throw std::runtime_error{error && *error ? error: "Could not select AST file."};
        }

        load_ast_file(locations[0]);
    } catch (const std::exception& exception) {
        mods::log::debug("Error picking AST file");
    }
}

void test_ast_decoder(ModContext*, void* data) {
    FilePickOptions options = FILE_PICK_OPTIONS_INIT;
    options.default_location = last_file_location.empty() ? nullptr : last_file_location.c_str();
    
    svc_file->pick_file(mod_ctx, &options, picked_ast_file, data);
    g_picking = true;
}

ModResult buildCarcoDefaultsTab(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Carco Defaults Folder";
    control.help_rml = "Path to folder containing required audio files for Carco Defaults";
    // control.binding = UI_BINDING_CONFIG_VAR;
    // control.config_var = g_ui->getConfigHandler()->getCarcoDefaultsFolderPathCvar();
    control.on_pressed = choose_folder;
    // control.is_disabled = disabled;
    ModResult result = add_control(left, control);

    control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Test AST Decoder";
    control.help_rml = "Choose a single AST file";
    control.on_pressed = test_ast_decoder;
    control.is_disabled = disabled;
    return add_control(left, control);
    
    // return MOD_OK;
}

void on_main_menu_close(ModContext*, UiWindowHandle, void*) {
    g_mainMusicMenu = 0;
}

void onOpenMainMenu(ModContext*, void* user_data) {
    if (g_mainMusicMenu != 0) {
        return;
    }

    UiTabDesc tabs[5] = {UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT};
    tabs[0].title = "Areas";
    tabs[0].build = &buildAreasTab;
    tabs[1].title = "Dungeons";
    tabs[1].build = &buildDungeonsTab;
    tabs[2].title = "Bosses";
    tabs[2].build = &buildBossesTab;
    tabs[3].title = "Cutscenes";
    tabs[3].build = &buildCutscenesTab;
    tabs[4].title = "Misc";
    tabs[4].build = &buildMiscTab;

    UiWindowDesc desc = UI_WINDOW_DESC_INIT;
    desc.tabs = tabs;
    desc.tab_count = 5;
    desc.on_closed = on_main_menu_close;

    mods::log::debug("pushing window");
    if (svc_ui->window_push(mod_ctx, &desc, &g_mainMusicMenu) != MOD_OK) {
        mods::log::debug("failed to open main menu");
    }
}

void on_music_player_close(ModContext*, UiWindowHandle, void*) {
    g_musicPlayer = 0;
}

void onOpenMusicPlayer(ModContext*, void* user_data) {
    if (g_musicPlayer != 0) {
        return;
    }

    UiTabDesc tabs[1] = {UI_TAB_DESC_INIT};
    tabs[0].title = "Music Player";
}

void on_carco_defaults_close(ModContext*, UiWindowHandle, void*) {
    g_carcoDefaults = 0;
}

void onOpenCarcoDefaults(ModContext*, void* user_data) {
    if (g_carcoDefaults != 0) {
        return;
    }

    UiTabDesc tabs[1] = {UI_TAB_DESC_INIT};
    tabs[0].title = "Carco Defaults";
    tabs[0].build = &buildCarcoDefaultsTab;

    UiWindowDesc desc = UI_WINDOW_DESC_INIT;
    desc.tabs = tabs;
    desc.tab_count = 1;
    desc.on_closed = on_carco_defaults_close;

    if (svc_ui->window_push(mod_ctx, &desc, &g_carcoDefaults) != MOD_OK) {
        mods::log::debug("Failed to open carco defaults");
    }
}

ModResult buildInitialPanel(ModContext*, UiElementHandle panel, void* user_data, ModError* error) {
    ModResult result;
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Open Main Music Menu";
    control.on_pressed = &onOpenMainMenu;
    result = add_control(panel, control);
    if (result != MOD_OK) {
        mods::set_error(error, result, "Failed to add music menu button");
    }

    control = UI_CONTROL_DESC_INIT;
    control.label = "Open Music Player";
    control.on_pressed = &onOpenMusicPlayer;
    result = add_control(panel, control);
    if (result != MOD_OK) {
        mods::set_error(error, result, "Failed to add music player menu button");
    }

    control = UI_CONTROL_DESC_INIT;
    control.label = "Carco Defaults";
    control.on_pressed = &onOpenCarcoDefaults;
    result = add_control(panel, control);
    if (result != MOD_OK) {
        mods::set_error(error, result, "Failed to add carco defaults menu button");
    }

    return result;
}

ModResult UiHandler::initialize(ConfigHandler* config_handler, AudioHandler* audio_handler) {
    configHandler = config_handler;
    audioHandler = audio_handler;
    g_ui = this;

    UiModsPanelDesc panelDesc = UI_MODS_PANEL_DESC_INIT;
    panelDesc.build = &buildInitialPanel;
    return svc_ui->register_mods_panel(mod_ctx, &panelDesc);
}