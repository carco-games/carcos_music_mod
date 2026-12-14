#include "ui.hpp"
#include "config.hpp"
#include "../defaults/carco_defaults.hpp"
#include "music_player.hpp"
#include <mods/svc/file.hpp>

IMPORT_SERVICE(UiService, svc_ui);

// Globals
UiWindowHandle g_mainMusicMenu;
UiWindowHandle g_musicPlayer;
UiWindowHandle g_carcoDefaults;
UiWindowHandle g_guide;
// Folder g_baseTracksFolder;
bool g_carcoDefaultCreationReady = false;
bool g_picking = false;
constexpr size_t queueLimit{256};
std::string last_file_location;

ModResult add_control(UiElementHandle pane, const UiControlDesc& desc) {
    return svc_ui->pane_add_control(mod_ctx, pane, &desc, nullptr);
}

std::string display_name(const char* selected) {
    std::array<char, 1024> name{};
    check(svc_file->display_name(mod_ctx, selected, name.data(), name.size()), "Reading file name");
    return name.data();
}

void load_track(const char* filepath) {
    check(svc_file->check(mod_ctx, filepath),
        "Accessing music (select it again if permission was revoked)");
    FileStreamHandle file{};
    check(svc_file->open(mod_ctx, filepath, FILE_OPEN_READ, &file), "Opening file");
    uint64_t size{};
    const auto sizeResult = svc_file->size(mod_ctx, file, &size);
    svc_file->close(mod_ctx, file);
    check(sizeResult, "Reading file size");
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
    } catch (const std::exception&) {
        mods::log::debug("Error picking file");
    }
}

void choose_file(ModContext*, void* data) {
    FilePickOptions options = FILE_PICK_OPTIONS_INIT;
    options.default_location = last_file_location.empty() ? nullptr : last_file_location.c_str();
    svc_file->pick_file(mod_ctx, &options, picked_file, data);
    g_picking = true;
}

bool disabled(ModContext*, void*) {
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

ModResult build_track_group(ModContext*, UiElementHandle pane, void* user_data, ModError* error) {
    mods::log::debug("Building group");
    TrackConfig* trackConfig = static_cast<TrackConfig*>(user_data);

    ModResult result = add_setting(pane, "Play Original", trackConfig->getPlayOriginal().getCvar(),
                         "Toggles track to play", UI_CONTROL_TOGGLE);
    if (result == MOD_OK) {
        result = add_setting(pane, "Custom Track Filepath", trackConfig->getFilepath().getCvar(),
                             "Filepath to custom song file", UI_CONTROL_FILE_PICKER);
    }
    if (result == MOD_OK) {
        result = add_setting(pane, "Volume", trackConfig->getVolume().getCvar(),
                             "Song volume", UI_CONTROL_NUMBER, 0, 100);
    }
    if (result == MOD_OK) {
        result = add_setting(pane, "Loop", trackConfig->getShouldLoop().getCvar(),
                             "Loop track", UI_CONTROL_TOGGLE);
    }
    if (result == MOD_OK) {
        result = add_setting(pane, "Loop Start Pos (Ms)", trackConfig->getLoopStartPosMs().getCvar(),
                             "Position for loops to start at", UI_CONTROL_NUMBER);
    }
    if (result == MOD_OK) {
        result = add_setting(pane, "Fade-In Duration (Ms)", trackConfig->getFadeInDurationMs().getCvar(),
                             "How long fade-in will last", UI_CONTROL_NUMBER);
    }
    if (result == MOD_OK) {
        result = add_setting(pane, "Fade-Out Duration (Ms)", trackConfig->getFadeOutDurationMs().getCvar(),
                             "How long fade-out will last", UI_CONTROL_NUMBER);
    }

    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register music entry settings");
    }

    return result;
}

std::vector<std::string> g_sectionBossNamesAdded;

ModResult add_track_options(UiElementHandle group_pane, UiElementHandle options_pane, TrackConfig& trackConfig, ModError* error) {
    ModResult result = MOD_OK;
    std::string trackName = trackConfig.getName();
    if (trackConfig.getIsBossTrack()) {
        // Get boss section name
        std::string bossName = trackConfig.getName();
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
        result = svc_ui->pane_add_section(mod_ctx, group_pane, trackName.c_str());
        if (result != MOD_OK) {
            return mods::set_error(error, result, "Failed to add section header");
        }
    }

    UiGroupDesc group = UI_GROUP_DESC_INIT;
    group.label = trackName.c_str();
    group.user_data = &trackConfig;
    group.build = build_track_group;
    return svc_ui->pane_add_group(mod_ctx, group_pane, options_pane, &group, nullptr);
}

ModResult buildAreasTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;

    const size_t numOfTracks = Z2DxGetConfig().getConfigGroup(TRACK_GeneralArea).getTrackConfigs().size();
    for (size_t i = 0; i < numOfTracks; i++) {
        result = add_track_options(left, right, Z2DxGetConfig().getTrackConfig(TRACK_GeneralArea, i), error);
    }

    return result;
}

ModResult buildDungeonsTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;

    const size_t numOfTracks = Z2DxGetConfig().getConfigGroup(TRACK_Dungeon).getTrackConfigs().size();
    for (size_t i = 0; i < numOfTracks; i++) {
        result = add_track_options(left, right, Z2DxGetConfig().getTrackConfig(TRACK_Dungeon, i), error);
    }

    return result;
}

ModResult buildBossesTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;

    g_sectionBossNamesAdded.clear();
    const size_t numOfTracks = Z2DxGetConfig().getConfigGroup(TRACK_Boss).getTrackConfigs().size();
    for (size_t i = 0; i < numOfTracks; i++) {
        result = add_track_options(left, right, Z2DxGetConfig().getTrackConfig(TRACK_Boss, i), error);
    }

    return result;
}

ModResult buildCutscenesTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;

    const size_t numOfTracks = Z2DxGetConfig().getConfigGroup(TRACK_Cutscene).getTrackConfigs().size();
    for (size_t i = 0; i < numOfTracks; i++) {
        result = add_track_options(left, right, Z2DxGetConfig().getTrackConfig(TRACK_Cutscene, i), error);
    }

    return result;
}

ModResult buildMinibossesTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;

    const size_t numOfTracks = Z2DxGetConfig().getConfigGroup(TRACK_Miniboss).getTrackConfigs().size();
    for (size_t i = 0; i < numOfTracks; i++) {
        result = add_track_options(left, right, Z2DxGetConfig().getTrackConfig(TRACK_Miniboss, i), error);
    }

    return result;
}

ModResult buildMiscTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;

    const size_t numOfTracks = Z2DxGetConfig().getConfigGroup(TRACK_Misc).getTrackConfigs().size();
    for (size_t i = 0; i < numOfTracks; i++) {
        result = add_track_options(left, right, Z2DxGetConfig().getTrackConfig(TRACK_Misc, i), error);
    }

    return result;
}

void folderListed(ModContext*, const FileEntry* entry, void* data) {
    if (!entry || entry->is_directory || !entry->name || !entry->location ||
        !supported_name(entry->name)) {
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

void picked_folder(ModContext*, ModResult result, const char* const* locations, uint32_t count, const char* error, void* data) {
    g_picking = false;

    if (result == MOD_UNAVAILABLE) {
        return;
    }

    Folder folder{};
    check(svc_file->list(mod_ctx, locations[0], folderListed, &folder), "Reading folder");
    std::sort(folder.entries.begin(), folder.entries.end(),
        [](const Entry& a, const Entry& b) { return a.name < b.name; });
    folder.folderPath = std::string(locations[0]);
    Z2DxSetBaseTracksFolder(folder);
    // g_baseTracksFolder = folder;
    last_file_location = folder.folderPath;
    Z2DxGetConfig().setBaseTracksFolderPath(folder.folderPath);
    g_carcoDefaultCreationReady = checkBaseTracksFolder(Z2DxGetBaseTracksFolder());

    if (!g_carcoDefaultCreationReady) {
        mods::log::debug("Missing Defaults");
        // Send toast warning that not all needed audio tracks for Carco defaults are present
    }
}

void choose_folder(ModContext*, void*) {
    FilePickOptions options = FILE_PICK_OPTIONS_INIT;
    options.default_location = last_file_location.empty() ? nullptr : last_file_location.c_str();
    auto* data = reinterpret_cast<void*>(static_cast<uintptr_t>(2));
    svc_file->pick_folder(mod_ctx, &options, picked_folder, data);
    g_picking = true;
}

void callCreateCarcoDefaults(ModContext*, void*) {
    if (Z2DxGetBaseTracksFolder().entries.size() == 0) {
        Folder folder{};
        check(svc_file->list(mod_ctx, Z2DxGetConfig().getBaseTracksFolderPath().c_str(), folderListed, &folder), "Reading base tracks folder");
        folder.folderPath = Z2DxGetConfig().getBaseTracksFolderPath();
    }


    prepareCarcoDefaults();
}

bool checkCarcoDefaultCreationReady(ModContext*, void*) {
    return g_carcoDefaultCreationReady;
}

void doNothing(ModContext*, void*) {}

struct BaseTracksFolderView { UiElementHandle folder, text, numOfTracks; };
BaseTracksFolderView g_baseTracksFolderView;

ModResult buildBaseTracksFolderGroup(ModContext*, UiElementHandle pane, void* data, ModError*) {
    auto& view = *static_cast<BaseTracksFolderView*>(data);
    view = {};

    ModResult result = svc_ui->pane_add_section(mod_ctx, pane, "Carco Defaults - Base Tracks Folder");
    if (result != MOD_OK) {
        return result;
    }

    // Row Creation Lambda Function
    const auto addRow = [&](UiElementHandle parent, const char* style, UiRowAlign align) {
        UiRowDesc desc = UI_ROW_DESC_INIT;
        desc.align = align;
        UiElementHandle row{};
        check(svc_ui->pane_add_row(mod_ctx, parent, &desc, &row), "Building base tracks folders row");
        if (style) {
            check(svc_ui->elem_set_class(mod_ctx, row, style, true), "Styling row");
        }

        return row;
    };

    // Folder Control Lambda Function
    const auto folderControl = [&](UiElementHandle pane, UiControlKind kind, const char* label, const char* iconStyle, UiPressedFn onPressed) {
        mods::log::debug("in lambda");
        UiControlDesc desc = UI_CONTROL_DESC_INIT;
        desc.kind = kind;
        desc.icon = iconStyle;
        desc.label = label;
        if (kind == UI_CONTROL_ICON_BUTTON) {
            mods::log::debug("Setting on_pressed");
            desc.on_pressed = onPressed;
        }
        return svc_ui->pane_add_control(mod_ctx, pane, &desc, &view.folder);
    };

    const auto folderRow = addRow(pane, nullptr, UI_ROW_ALIGN_START);
    std::string folderStyle = "create_new_folder";
    result = folderControl(folderRow, UI_CONTROL_ICON_BUTTON, "Add Folder", folderStyle.c_str(), choose_folder);
    if (result != MOD_OK) {
        return result;
    }

    std::string folderPath = Z2DxGetConfig().getBaseTracksFolderPath();
    result = svc_ui->pane_add_text(mod_ctx, folderRow, folderPath.c_str(), &view.text);
    if (result != MOD_OK) {
        return result;
    }

    const auto numOfTracksRow = addRow(pane, nullptr, UI_ROW_ALIGN_START);
    std::string style = "info";
    result = folderControl(numOfTracksRow, UI_CONTROL_ICON_BUTTON, "Info", style.c_str(), doNothing);

    std::string num = std::to_string(Z2DxGetBaseTracksFolder().entries.size());
    std::string trackNumsString = "Number of tracks in folder: " + num;
    result = svc_ui->pane_add_text(mod_ctx, numOfTracksRow, trackNumsString.c_str(), &view.numOfTracks);
    if (result != MOD_OK) {
        return result;
    }

    return result;
}

ModResult buildCarcoDefaultsTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError*) {
    UiGroupDesc group = UI_GROUP_DESC_INIT;
    group.label = "Base Tracks Folder";
    group.build = buildBaseTracksFolderGroup;
    group.user_data = &g_baseTracksFolderView;
    ModResult result = svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr);
    if (result != MOD_OK) {
        return result;
    }


    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Create Carco Defaults";
    control.help_rml = "Create WAV files for Carco Defaults Mode";
    control.on_pressed = callCreateCarcoDefaults;
    // control.is_disabled = checkCarcoDefaultCreationReady;
    result = add_control(left, control);
    if (result != MOD_OK) {
        return result;
    }

    control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Set Carco Defaults";
    control.help_rml = "Configure track replacements with Carco Defaults";
    control.on_pressed = setCarcoDefaults;
    control.is_disabled = checkCarcoDefaultsExist;
    return add_control(left, control);
}

void on_main_menu_close(ModContext*, UiWindowHandle, void*) {
    g_mainMusicMenu = 0;
}

void openMainMenu(ModContext*, void*) {
    if (g_mainMusicMenu != 0) {
        return;
    }

    UiTabDesc tabs[6] = {UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT};
    tabs[0].title = "Areas";
    tabs[0].build = buildAreasTab;
    tabs[1].title = "Dungeons";
    tabs[1].build = buildDungeonsTab;
    tabs[2].title = "Bosses";
    tabs[2].build = buildBossesTab;
    tabs[3].title = "Cutscenes";
    tabs[3].build = buildCutscenesTab;
    tabs[4].title = "Minibosses";
    tabs[4].build = buildMinibossesTab;
    tabs[5].title = "Misc";
    tabs[5].build = buildMiscTab;

    UiWindowDesc desc = UI_WINDOW_DESC_INIT;
    desc.tabs = tabs;
    desc.tab_count = 6;
    desc.on_closed = on_main_menu_close;

    mods::log::debug("pushing window");
    if (svc_ui->window_push(mod_ctx, &desc, &g_mainMusicMenu) != MOD_OK) {
        mods::log::debug("failed to open main menu");
    }
}

void on_music_player_close(ModContext*, UiWindowHandle, void*) {
    g_musicPlayer = 0;
}

MusicPlayerView playerView{};

void openMusicPlayer(ModContext*, void*) {
    if (g_musicPlayer != 0) {
        return;
    }

    UiTabDesc tabs[] = {UI_TAB_DESC_INIT};
    tabs[0].title = "Music Player";
    tabs[0].build = buildPlayer;
    tabs[0].update = updateMusicPlayerView;
    tabs[0].user_data = &playerView;

    UiWindowDesc desc = UI_WINDOW_DESC_INIT;
    desc.tabs = tabs;
    desc.tab_count = std::size(tabs);
    desc.rcss = "window { max-width: 960dp; max-height: 600dp; }";
    desc.on_closed = [](ModContext*, UiWindowHandle, void*) {
        g_musicPlayer = 0;
        playerView = {};
    };

    try {
        check(svc_ui->window_push(mod_ctx, &desc, &g_musicPlayer), "Opening music player");
    } catch (const std::exception& exception) {
        printf(exception.what());
    }
}

void on_carco_defaults_close(ModContext*, UiWindowHandle, void*) {
    g_carcoDefaults = 0;
}

void openCarcoDefaults(ModContext*, void*) {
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

UiElementHandle carcoDefaultsStep1Elem = 0;
UiElementHandle carcoDefaultsStep2Elem = 0;
UiElementHandle carcoDefaultsStep3Elem = 0;
UiElementHandle carcoDefaultsChecklistElem = 0;
bool g_defaultsChecklistBuilt = false;

void on_guide_close(ModContext*, UiWindowHandle, void*) {
    g_guide = 0;
    carcoDefaultsStep1Elem = 0;
    carcoDefaultsStep2Elem = 0;
    carcoDefaultsStep3Elem = 0;
    carcoDefaultsChecklistElem = 0;
    g_defaultsChecklistBuilt = false;
}

void do_nothing(ModContext*, void*) {
    return;
}

ModResult buildTrackReplacementGuide(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle, void*, ModError*) {
    // Replacing tracks guide
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Replacing Tracks";
    control.on_pressed = do_nothing;
    control.help_rml =
        "<b>How To Replace A Track:</b><br/><br/>"
        "<b>1)</b> Find the track you want to replace in the Main Music Menu<br/>"
        "<b>2)</b> Set the 'Custom Track Filepath' to the song you want to use<br/>"
        "<b>3)</b> Set any other customizations you would like to<br/>"
        "<b>4)</b> Turn 'Play Original' to <b>Off</b><br/>"
        "<b>5)</b> Your custom track will now play instead of the original!<br/>";
    ModResult result = add_control(left, control);
    if (result != MOD_OK) {
        return result;
    }

    // Loop setting guide
    control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Setting Loops";
    control.on_pressed = do_nothing;
    control.help_rml =
        "<b>How To Set A Loop:</b><br/><br/>"
        "<b>1)</b> Find the track you want to loop in the Main Music Menu<br/>"
        "<b>2)</b> Set 'Loop Start Pos (Ms)' to the millisecond position you want "
        "the track to return to once it reaches its end<br/>";
    result = add_control(left, control);
    if (result != MOD_OK) {
        return result;
    }

    // Fades guide
    control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Setting Fades";
    control.on_pressed = do_nothing;
    control.help_rml =
        "<b>Setting Fade-Ins and Fade-Outs:</b><br/><br/>"
        "<b>1)</b> Find the track you want to fade in the Main Music Menu<br/>"
        "<b>2)</b> Set 'Fade-In/Out Duration (Ms)' to the millisecond duration "
        "of your desired fade<br/>"
        "<b>3)</b> Any time your custom song plays, the fade will be applied accordingly!<br/><br/>"
        "<b>Note</b>: If your custom song already has a fade-in or fade-out in the track "
        "itself, setting the fades in the music menu is unnecessary";
    result = add_control(left, control);
    if (result != MOD_OK) {
        return result;
    }

    // Advanced loop setting tips
    control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Advanced Loop Tips";
    control.on_pressed = do_nothing;
    control.help_rml =
        "The following is my personal process for creating a clean loop:<br/><br/>"
        "<b>1)</b> Open an audio editing software such as Audacity and put the "
        "song to be edited on the track<br/>"
        "<b>2)</b> Determine the millisecond starting position of the loop<br/>"
        "<b>3)</b> Take a portion of the song prior to and ending at the starting loop position. "
        "Copy the clip to a second track<br/>"
        "<b>4)</b> Place a fade-in effect on the clip<br/>"
        "<b>5)</b> Place a fade-out effect at the end of the original track<br/>"
        "<b>6)</b> Place the clip wherever you see fit around the end of the song<br/>"
        "<b>7)</b> Export the new song wherever you want to keep your custom songs<br/><br/>"
        "The end result should essentially be that your song crossfades into the "
        "starting loop position<br/><br/><b>Don't forget to set the loop start position "
        "in the Main Music Menu of the mod!</b>";
    return add_control(left, control);
}

std::string checkBaseTrackAdded(std::string name) {
    std::string folderpath = Z2DxGetConfig().getBaseTracksFolderPath();
    if (folderpath == "") {
        return name + " ";
    }

    if (checkBaseTrackExists(name, folderpath)) {
        return "[X] " + name + " | ";
    }

    return name + " ";
}

std::string buildChecklist() {
    return
        "The checklist below lists out every song that Carco Defaults can edit. The format is:<br/>"
        "'Name you should give your recording' | 'Original song name' | 'Artist'<br/>"
        "Once you have set the base tracks folder in the Carco Defaults menu, '[X]' will "
        "appear beside each song you have already added in the folder!<br/><br/>"
        "- " + checkBaseTrackAdded("Armogohma") + "Twilit Arachnid Armogohma | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Blizzeta") + "Twilit Ice Mass Blizzeta | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Diababa") + "Twilit Parasite Diababa | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Faron_Light_Spirit") + "Light Spirit's Message | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Faron_Woods") + "Faron Woods | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Fyrus") + "Twilight Princess: Fyrus Orchestral Arrangement | The Noble Demon<br/>"
        "- " + checkBaseTrackAdded("Ganon") + "Throne of the Demon Thief (Part 2) | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Ganondorf") + "Dark Lord Ganondorf | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Gerudo_Desert") + "Gerudo Desert | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Hidden_Village") + "Hidden Village | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("History_Of_Light_And_Shadow") + "History of Light and Shadow | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Hyrule_Castle") + "Hyrule Castle | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Hyrule_Castle_Overtaken") + "Hyrule Castle Overtaken | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Ilia") + "Ilia | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Into_The_Twilight") + "Into the Twilight | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Kakariko_Village") + "Kakariko Village | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Lake_Hylia") + "Lake Hylia | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Midna") + "Midna | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Midnas_Lament") + "Midna's Lament | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Morpheel") + "Twilit Dragon Argorok | ZREO: Second Quest (Both bosses use essentially the same song)<br/>"
        "- " + checkBaseTrackAdded("Ook") + "Ook and the Boomerang | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Princess_Zelda") + "Princess Zelda | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Puppet_Zelda") + "Throne of the Demon Thief (Part 1) | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Ralis") + "Ralis, Prince of the Zoras | ZREO: Second Quest";
}

ModResult buildCarcoDefaultsGuide(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError*) {
    mods::log::debug("Building Carco Defaults guide");
    carcoDefaultsStep1Elem = 0;
    carcoDefaultsStep2Elem = 0;
    carcoDefaultsStep3Elem = 0;
    carcoDefaultsChecklistElem = 0;
    // Step 1 - Understanding Carco Defaults Mode
    UiGroupDesc group = UI_GROUP_DESC_INIT;
    group.label = "Step 1 - Understanding Carco Defaults Mode";
    group.build = [](ModContext*, UiElementHandle pane, void*, ModError*) -> ModResult {
        return svc_ui->pane_add_rml(mod_ctx, pane,
            "Carco Defaults Mode is how you can set your game to use replacement tracks "
            "that I have personally curated! However, this mod does so without providing the base "
            "music asset files. <b>This mod cannot and will not provide any raw audio assets!</b><br/>"
            "There are multiple reasons why that is the case, but I still wanted to make a way to "
            "enjoy modern arrangements of this game's music with as little work from the user as possible.<br/>"
            "So I developed an audio editing system that will be able to take specific songs that you provide "
            "to the mod and edit them in all necessary ways for them to fit seamlessly into the game! "
            "This guide will walk you through the entire process of setting up everything the mod "
            "needs to make Carco Defaults Mode work!<br/><br/>"
            "<b>This mode is not required for the mod! You are free to replace tracks with whatever "
            "songs you would like!</b>",
            &carcoDefaultsStep1Elem
        );
    };
    ModResult result = svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr);
    if (result != MOD_OK) {
        return result;
    }

    // Step 2 - Gathering The Base Tracks
    group = UI_GROUP_DESC_INIT;
    group.label = "Step 2 - Gathering The Base Tracks";
    group.build = [](ModContext*, UiElementHandle pane, void*, ModError*) -> ModResult {
        return svc_ui->pane_add_rml(mod_ctx, pane,
            "The following steps will guide you in gathering and preparing the base tracks required "
            "for Carco Defaults Mode:<br/><br/>"
            "<b>1)</b> Create a folder on your device where you will store the base tracks. The folder can "
            "be named whatever you would like.<br/>"
            "<b>2)</b> At the bottom of this guide is a checklist of songs that Carco Defaults Mode can "
            "edit. <b>There is no minimum requirement.</b> You can prepare as many base tracks as "
            "you would like and Carco Defaults Mode will edit whichever songs you provide.<br/>"
            "<b>3)</b> You will need to get a clean recording of each song that you would like to use. "
            "My recommendation is to use Audacity. It is free and has plenty of guides on how to record "
            "your device's audio. But you can get the recordings however you would like!<br/>"
            "<b>4)</b> I recommend recording a couple of seconds of silence before each song, along with "
            "padding at the end of the song. The end padding can be silence or whatever other audio occurs "
            "after the song. My editing system will find the first audible millisecond "
            "of the song and trim the track from there to a predefined end position. <b>Not following "
            "this step could result in unexpected audio being used by the mod.</b><br/>"
            "<b>5)</b> Once you have your recording, save it as an audio file (.wav, .ogg, etc.) in the folder "
            "from step 1 of this section. <b>The name of the recordings MUST match the checklist EXACTLY!</b><br/>"
            "<b>6)</b> Open the Carco Defaults menu from the mod's initial menu and set the base tracks folder "
            "to the folder with your recordings.<br/>",
            &carcoDefaultsStep2Elem
        );
    };
    result = svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr);
    if (result != MOD_OK) {
        return result;
    }

    // Step 3 - Using Carco Defaults Mode
    group = UI_GROUP_DESC_INIT;
    group.label = "Step 3 - Using Carco Defaults Mode";
    group.build = [](ModContext*, UiElementHandle pane, void*, ModError*) -> ModResult {
        return svc_ui->pane_add_rml(mod_ctx, pane,
            "Once you have provided the mod with the filepath to your folder of recordings, you are "
            "ready to use Carco Defaults Mode!<br/><br/>"
            "<b>1)</b> In the Carco Defaults Menu, click the button that says 'Create Carco Defaults'. This "
            "will do two things. Firstly, it will take your recordings and trim them down to the parts "
            "of each song needed by Carco Defaults Mode. Secondly, it will use those trimmed tracks to "
            "create every track that Carco Defaults Mode can make for use in the game.<br/>"
            "<b>2)</b> Your game will likely look frozen, but don't panic! The mod is simply performing all the "
            "track editing operations. You should still be able to hear sound effects from the game.<br/>"
            "<b>3)</b> Once you see the notification that Carco Defaults editing has been completed, click on the "
            "button that says 'Enable Carco Defaults Mode'. This will change the Main Music Menu settings "
            "to use the custom tracks created by Carco Defaults. And that's it! Enjoy!",
            &carcoDefaultsStep3Elem
        );
    };
    result = svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr);
    if (result != MOD_OK) {
        return result;
    }

    // Checklist
    group = UI_GROUP_DESC_INIT;
    group.label = "Carco Defaults Checklist";
    group.build = [](ModContext*, UiElementHandle pane, void*, ModError*) -> ModResult {
        return svc_ui->pane_add_rml(mod_ctx, pane, buildChecklist().c_str(), &carcoDefaultsChecklistElem);
    };
    g_defaultsChecklistBuilt = true;

    return svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr);
}

ModResult updateCarcoDefaultsChecklist(ModContext*, void*, ModError*) {
    if (g_defaultsChecklistBuilt) {
        std::string checklist = buildChecklist();

        if (carcoDefaultsChecklistElem == 0) {
            return MOD_OK;
        }

        svc_ui->elem_set_rml(mod_ctx, carcoDefaultsChecklistElem, checklist.c_str());
    }
    return MOD_OK;
}

void openGuides(ModContext*, void*) {
    if (g_guide != 0) {
        return;
    }

    UiTabDesc tabs[2] = {UI_TAB_DESC_INIT, UI_TAB_DESC_INIT};
    tabs[0].title = "Track Replacement";
    tabs[0].build = buildTrackReplacementGuide;
    tabs[1].title = "Carco Defaults";
    tabs[1].build = buildCarcoDefaultsGuide;
    tabs[1].update = updateCarcoDefaultsChecklist;

    UiWindowDesc desc = UI_WINDOW_DESC_INIT;
    desc.tabs = tabs;
    desc.tab_count = 2;
    desc.rcss = "window { max-width: 1200dp; }";
    desc.on_closed = on_guide_close;

    if (svc_ui->window_push(mod_ctx, &desc, &g_guide) != MOD_OK) {
        mods::log::debug("Failed to open guides");
    }
}

ModResult buildModPanel(ModContext*, UiElementHandle panel, void*, ModError* error) {    
    // Add main music menu button
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Open Main Music Menu";
    control.on_pressed = openMainMenu;
    ModResult result = add_control(panel, control);
    if (result != MOD_OK) {
        mods::set_error(error, result, "Failed to add music menu button");
    }

    // Add music player button
    control = UI_CONTROL_DESC_INIT;
    control.label = "Open Music Player";
    control.on_pressed = openMusicPlayer;
    result = add_control(panel, control);
    if (result != MOD_OK) {
        mods::set_error(error, result, "Failed to add music player menu button");
    }

    // Add Carco Defaults button
    control = UI_CONTROL_DESC_INIT;
    control.label = "Carco Defaults";
    control.on_pressed = openCarcoDefaults;
    result = add_control(panel, control);
    if (result != MOD_OK) {
        mods::set_error(error, result, "Failed to add carco defaults menu button");
    }

    // Add guides button
    control = UI_CONTROL_DESC_INIT;
    control.label = "Guides";
    control.on_pressed = openGuides;
    return add_control(panel, control);
}

ModResult updateModPanel(ModContext*, void*, ModError*) {
    return MOD_OK;
}

ModResult UiHandler::initialize() {
    // Register styles
    UiStyleHandle style{};
    const auto styleResult = svc_ui->register_styles_file(mod_ctx, UI_SCOPE_WINDOW, "player.rcss", &style);
    if (styleResult != MOD_OK) {
        return styleResult;
    }

    // Build mod panel
    UiModsPanelDesc panel = UI_MODS_PANEL_DESC_INIT;
    panel.build = buildModPanel;
    panel.update = updateModPanel;
    ModResult result = svc_ui->register_mods_panel(mod_ctx, &panel);
    if (result != MOD_OK) {
        return result;
    }

    // Build music mod menu tab button
    UiMenuTabDesc menu = UI_MENU_TAB_DESC_INIT;
    menu.label = "Music Mod";
    menu.on_selected = openMainMenu;
    UiMenuTabHandle menuHandle{};
    result = svc_ui->register_menu_tab(mod_ctx, &menu, &menuHandle);
    if (result != MOD_OK) {
        return result;
    }

    // Build music player tab button
    menu = UI_MENU_TAB_DESC_INIT;
    menu.label = "Music Player";
    menu.on_selected = openMusicPlayer;
    UiMenuTabHandle playerHandler{};
    return svc_ui->register_menu_tab(mod_ctx, &menu, &playerHandler);
}