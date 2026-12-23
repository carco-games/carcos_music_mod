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
bool g_missingDefaults = false;
bool g_picking = false;
constexpr size_t queueLimit{256};
std::string last_file_location;

ModResult add_control(UiElementHandle pane, const UiControlDesc& desc) {
    return svc_ui->pane_add_control(mod_ctx, pane, &desc, nullptr);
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

std::vector<std::string> g_sectionBossNamesAdded;

ModResult add_track_options(UiElementHandle group_pane, UiElementHandle options_pane, TrackConfig& trackConfig, ModError* error) {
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
            check(svc_ui->pane_add_section(mod_ctx, group_pane, bossName.c_str()), "Adding boss name header");
            g_sectionBossNamesAdded.emplace_back(bossName);

            // Place Dynamic Music options as needed
            UiControlDesc control = UI_CONTROL_DESC_INIT;
            control.kind = UI_CONTROL_TOGGLE;
            control.label = "Play Dynamic Music";
            control.help_rml = "Having this setting on will switch boss music between the normal music and the vulnerable theme";
            control.binding = UI_BINDING_CONFIG_VAR;
            ConfigVarHandle* dynamicMusicCvar = Z2DxGetConfig().getDynamicMusicCvar(trackConfig.getTrackID());
            if (dynamicMusicCvar && (trackConfig.getTrackType() != TRACK_Miniboss || trackConfig.getTrackID() == MB_OOK_INTRO)) {
                control.config_var = *dynamicMusicCvar;
                check(add_control(group_pane, control), "Adding dynamic music option");
            }
        }
    } else {
        check(svc_ui->pane_add_section(mod_ctx, group_pane, trackName.c_str()), "Adding track name section header");
    }

    UiGroupDesc group = UI_GROUP_DESC_INIT;
    group.label = trackName.c_str();
    group.user_data = &trackConfig;

    static const auto addSetting = [](UiElementHandle pane, const char* label, ConfigVarHandle cvar, const char* help,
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
            control.on_pressed = [](ModContext*, void* data) {
                FilePickOptions options = FILE_PICK_OPTIONS_INIT;
                options.default_location = last_file_location.empty() ? nullptr : last_file_location.c_str();
                svc_file->pick_file(mod_ctx, &options, picked_file, data);
                g_picking = true;
            };

            control.is_disabled = [](ModContext*, void*) {
                return g_picking;
            };
        }
        return add_control(pane, control);
    };

    group.build = [](ModContext*, UiElementHandle pane, void* data, ModError*) {
        TrackConfig* trackConfig = static_cast<TrackConfig*>(data);
        check(addSetting(pane, "Play Original", trackConfig->getPlayOriginal().getCvar(), "Toggles track to play", UI_CONTROL_TOGGLE), "Adding playOriginal");
        check(addSetting(pane, "Custom Track Filepath", trackConfig->getFilepath().getCvar(), "Filepath to custom song file", UI_CONTROL_FILE_PICKER), "Adding filepath");
        check(addSetting(pane, "Volume", trackConfig->getVolume().getCvar(), "Song volume", UI_CONTROL_NUMBER, 0, 100), "Adding volume");
        check(addSetting(pane, "Duck", trackConfig->getDuckOriginal().getCvar(), "Duck Original Music", UI_CONTROL_TOGGLE), "Adding duck");
        check(addSetting(pane, "Loop", trackConfig->getShouldLoop().getCvar(), "Loop track", UI_CONTROL_TOGGLE), "Adding loop");
        check(addSetting(pane, "Loop Start Pos (Ms)", trackConfig->getLoopStartPosMs().getCvar(), "Position for loops to start at", UI_CONTROL_NUMBER), "Adding loop start pos");
        check(addSetting(pane, "Fade-In Duration (Ms)", trackConfig->getFadeInDurationMs().getCvar(), "How long fade-in will last", UI_CONTROL_NUMBER), "Adding fade-in");
        check(addSetting(pane, "Fade-Out Duration (Ms)", trackConfig->getFadeOutDurationMs().getCvar(), "How long fade-out will last", UI_CONTROL_NUMBER), "Adding fade-out");
        return MOD_OK;
    };
    
    return svc_ui->pane_add_group(mod_ctx, group_pane, options_pane, &group, nullptr);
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
    last_file_location = folder.folderPath;
    Z2DxGetConfig().setBaseTracksFolderPath(folder.folderPath);
    g_missingDefaults = checkBaseTracksFolder(Z2DxGetBaseTracksFolder());

    UiToastDesc toast = UI_TOAST_DESC_INIT;
    toast.title_rml = "Carco Defaults";
    toast.duration_ms = 5000;
    if (!g_missingDefaults) {
        toast.body_rml = "Missing base tracks. Please refer to checklist in \"Guides\"";
    } else {
        toast.body_rml = "All base tracks found!";
    }
    check(svc_ui->push_toast(mod_ctx, &toast), "Pushing missing defaults toast");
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

    UiToastDesc toast = UI_TOAST_DESC_INIT;
    toast.title_rml = "Carco Defaults";
    toast.duration_ms = 2000;
    toast.body_rml = "Creating Carco Defaults";
    check(svc_ui->push_toast(mod_ctx, &toast), "Pushing Carco Defaults creation toast");
    
    prepareCarcoDefaults();
}

struct BaseTracksFolderView {
    void clear() { folderIcon = folderPath = infoIcon = numOfTracks = {}; }
    UiElementHandle group, folderIcon, folderPath, infoIcon, numOfTracks;
};

struct CarcoDefaultsView {    
    BaseTracksFolderView baseTracksFolderView;
    struct { UiElementHandle group, addIcon, addLabel, progressBar, numOfDefaults, completeIcon; } createCarcoDefaultsView;
};

CarcoDefaultsView g_carcoDefaultsView{};

ModResult updateCarcoDefaultsTab(ModContext*, void* data, ModError*) {
    auto& view = *static_cast<BaseTracksFolderView*>(data);
    if (view.group != 0) {
        if (view.folderPath == 0) {
            return MOD_OK;
        }
        std::string folderPath = Z2DxGetConfig().getBaseTracksFolderPath();
        check(svc_ui->elem_set_text(mod_ctx, view.folderPath, folderPath.c_str()), "Setting folder path text");

        if (view.numOfTracks == 0) {
            return MOD_OK;
        }
        
        std::string tracksNumString = "Number of tracks in folder: " + std::to_string(Z2DxGetBaseTracksFolder().entries.size());
        check(svc_ui->elem_set_text(mod_ctx, view.numOfTracks, tracksNumString.c_str()), "Setting num of tracks text");
    }

    return MOD_OK;
}

ModResult buildBaseTracksFolderGroup(ModContext*, UiElementHandle pane, void* data, ModError*) {
    auto& view = *static_cast<CarcoDefaultsView*>(data);
    view.baseTracksFolderView.clear();

    check(svc_ui->pane_add_section(mod_ctx, pane, "Carco Defaults - Base Tracks Folder"), "Adding section");

    const auto folderRow = addRow(pane);
    std::string folderIconStyle = "create_new_folder";
    check(addRowItem(folderRow, UI_CONTROL_ICON_BUTTON, "Add Folder", folderIconStyle.c_str(), choose_folder, &view.baseTracksFolderView.folderIcon), "Adding folder icon");

    std::string folderPath = Z2DxGetConfig().getBaseTracksFolderPath();
    check(svc_ui->pane_add_text(mod_ctx, folderRow, folderPath.c_str(), &view.baseTracksFolderView.folderPath), "Adding folder path text");

    const auto numOfTracksRow = addRow(pane);
    std::string style = "info";
    check(addRowItem(numOfTracksRow, UI_CONTROL_ICON_BUTTON, "Info", style.c_str(), do_nothing, &view.baseTracksFolderView.infoIcon), "Adding info icon");

    std::string num = std::to_string(Z2DxGetBaseTracksFolder().entries.size());
    std::string trackNumsString = "Number of tracks in folder: " + num;
    check(svc_ui->pane_add_text(mod_ctx, numOfTracksRow, trackNumsString.c_str(), &view.baseTracksFolderView.numOfTracks), "Adding num of tracks text");

    return MOD_OK;
}

ModResult buildCreateCarcoDefaultsGroup(ModContext*, UiElementHandle pane, void* data, ModError*) {
    // Reset other views
    auto& view = *static_cast<CarcoDefaultsView*>(data);
    auto& baseTracksFolderView = view.baseTracksFolderView;
    baseTracksFolderView.clear();

    auto& createView = view.createCarcoDefaultsView;
    
    check(svc_ui->pane_add_section(mod_ctx, pane, "Carco Defaults - Create Defaults"), "Create Defaults section header");
    
    const auto createRow = addRow(pane);
    std::string addIconStr = "add";

    const auto isCreateCarcoDefaultsDisabled = [](ModContext* ctx, void* data) {
        return Z2DxIsCarcoDefaultsCreationActive();
    };

    check(addRowItem(createRow, UI_CONTROL_ICON_BUTTON, "Begin Defaults Creation", addIconStr.c_str(), callCreateCarcoDefaults, &createView.addIcon, isCreateCarcoDefaultsDisabled), "Adding add icon to create row");
    std::string addIconLabel = "Click to begin defaults creation";
    check(svc_ui->pane_add_text(mod_ctx, createRow, addIconLabel.c_str(), &createView.addLabel), "Adding label to create row");

    return MOD_OK;
}

ModResult buildConfigureTrackReplacementsGroup(ModContext*, UiElementHandle pane, void* data, ModError*) {
    auto& view = *static_cast<CarcoDefaultsView*>(data);
    auto& baseTracksFolderView = view.baseTracksFolderView;
    baseTracksFolderView.clear();

    check(svc_ui->pane_add_section(mod_ctx, pane, "Carco Defaults - Configure Track Replacements"), "Section header");

    const auto configureRow = addRow(pane);
    std::string settingsIconStr = "settings";
    check(addRowItem(configureRow, UI_CONTROL_ICON_BUTTON, "Configure Track Replacements", settingsIconStr.c_str(), setCarcoDefaults, nullptr), "config icon");
    std::string configIconLabel = "Click to configure track replacements";
    check(svc_ui->pane_add_text(mod_ctx, configureRow, configIconLabel.c_str(), nullptr), "configure label");

    return MOD_OK;
}

ModResult buildCarcoDefaultsTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError*) {
    UiGroupDesc group = UI_GROUP_DESC_INIT;
    group.label = "Base Tracks Folder";
    group.build = buildBaseTracksFolderGroup;
    group.user_data = &g_carcoDefaultsView;
    check(svc_ui->pane_add_group(mod_ctx, left, right, &group, &g_carcoDefaultsView.baseTracksFolderView.group), "Adding base tracks folder group");

    group = UI_GROUP_DESC_INIT;
    group.label = "Create Carco Defaults";
    group.build = buildCreateCarcoDefaultsGroup;
    group.user_data = &g_carcoDefaultsView;
    check(svc_ui->pane_add_group(mod_ctx, left, right, &group, &g_carcoDefaultsView.createCarcoDefaultsView.group), "Adding create group");
    
    group = UI_GROUP_DESC_INIT;
    group.label = "Configure Track Replacements";
    group.build = buildConfigureTrackReplacementsGroup;
    group.user_data = &g_carcoDefaultsView;
    check(svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr), "Adding configure group");
    return MOD_OK;
}

void resetTabConfigs(ModContext*, void* data) {
    TrackType type = static_cast<TrackType>(reinterpret_cast<uintptr_t>(data));
    Z2DxGetConfig().getConfigGroup(type).resetConfigs();
}

void openMainMenu(ModContext*, void*) {
    if (g_mainMusicMenu != 0) {
        return;
    }

    UiTabDesc tabs[7] = {UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT};
    tabs[0].title = "Areas";
    tabs[0].user_data = reinterpret_cast<void*>(static_cast<uintptr_t>(TRACK_GeneralArea));
    tabs[1].title = "Dungeons";
    tabs[1].user_data = reinterpret_cast<void*>(static_cast<uintptr_t>(TRACK_Dungeon));
    tabs[2].title = "Bosses";
    tabs[2].user_data = reinterpret_cast<void*>(static_cast<uintptr_t>(TRACK_Boss));
    tabs[3].title = "Cutscenes";
    tabs[3].user_data = reinterpret_cast<void*>(static_cast<uintptr_t>(TRACK_Cutscene));
    tabs[4].title = "Minibosses";
    tabs[4].user_data = reinterpret_cast<void*>(static_cast<uintptr_t>(TRACK_Miniboss));
    tabs[5].title = "Misc";
    tabs[5].user_data = reinterpret_cast<void*>(static_cast<uintptr_t>(TRACK_Misc));
    tabs[6].title = "Fanfare";
    tabs[6].user_data = reinterpret_cast<void*>(static_cast<uintptr_t>(TRACK_Fanfare));

    const auto buildTab = [](ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void* data, ModError* error) {
        TrackType type = static_cast<TrackType>(reinterpret_cast<uintptr_t>(data));

        UiControlDesc control = UI_CONTROL_DESC_INIT;
        control.kind = UI_CONTROL_BUTTON;
        control.label = "Reset Replacements";
        control.help_rml = "Reset track replacement settings for every track in this tab";
        control.on_pressed = resetTabConfigs;
        control.user_data = reinterpret_cast<void*>(static_cast<uintptr_t>(type));
        check(add_control(left, control), "Adding reset configs button");

        const size_t numOfTracks = Z2DxGetConfig().getConfigGroup(type).getTrackConfigs().size();
        for (size_t i = 0; i < numOfTracks; i++) {
            check(add_track_options(left, right, Z2DxGetConfig().getTrackConfig(type, i), error), "Adding Track Replacement Options");
        }
        g_sectionBossNamesAdded.clear();
        return MOD_OK;
    };

    for (size_t i = 0; i < std::size(tabs); i++) {
        tabs[i].build = buildTab;
    }

    UiWindowDesc desc = UI_WINDOW_DESC_INIT;
    desc.tabs = tabs;
    desc.tab_count = 7;
    desc.on_closed = [](ModContext*, UiWindowHandle, void*) {
        g_mainMusicMenu = 0;
    };

    check(svc_ui->window_push(mod_ctx, &desc, &g_mainMusicMenu), "Pushing main menu");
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

    check(svc_ui->window_push(mod_ctx, &desc, &g_musicPlayer), "Opening music player");
}

void openCarcoDefaults(ModContext*, void*) {
    if (g_carcoDefaults != 0) {
        return;
    }

    UiTabDesc tabs[1] = {UI_TAB_DESC_INIT};
    tabs[0].title = "Carco Defaults";
    tabs[0].build = buildCarcoDefaultsTab;
    tabs[0].update = updateCarcoDefaultsTab;
    tabs[0].user_data = &g_carcoDefaultsView;

    UiWindowDesc desc = UI_WINDOW_DESC_INIT;
    desc.tabs = tabs;
    desc.tab_count = 1;
    desc.on_closed = [](ModContext*, UiWindowHandle, void*) {
        g_carcoDefaults = 0;
        g_carcoDefaultsView = {};
    };

    check(svc_ui->window_push(mod_ctx, &desc, &g_carcoDefaults), "Pushing carco defaults menu");
}

struct CarcoDefaultsGuideView { UiElementHandle step1, step2, step3, checklist; };
CarcoDefaultsGuideView g_carcoDefaultsGuideView;

ModResult buildTrackReplacementGuide(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle, void*, ModError*) {
    g_carcoDefaultsGuideView.checklist = {};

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
    check(add_control(left, control), "Adding track replacement instructions");

    // Loop setting guide
    control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Setting Loops";
    control.on_pressed = do_nothing;
    control.help_rml =
        "<b>How To Set A Loop:</b><br/><br/>"
        "<b>1)</b> Find the track you want to loop in the Main Music Menu<br/>"
        "<b>2)</b> Set 'Loop Start Pos (Ms)' to the millisecond position you want "
        "the track to return to once it reaches its end<br/>"
        "<b>3)</b> Turn 'Loop' option on";
    check(add_control(left, control), "Adding loop setting instructions");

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
    check(add_control(left, control), "Adding fade-in/fade-out instructions");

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

std::string buildChecklist() {
    const auto checkBaseTrackAdded = [](std::string name) {
        std::string folderpath = Z2DxGetConfig().getBaseTracksFolderPath();
        if (folderpath == "") {
            return name + " | ";
        }

        if (checkBaseTrackExists(name, folderpath)) {
            return "[X] " + name + " | ";
        }

        return name + " | ";
    };

    return
        "The checklist below lists out every song that Carco Defaults can edit. The format is:<br/>"
        "'Name you should give your recording' | 'Original song name' | 'Artist'<br/>"
        "Once you have set the base tracks folder in the Carco Defaults menu, '[X]' will "
        "appear beside each song you have already added in the folder!<br/><br/>"
        "- " + checkBaseTrackAdded("Armogohma") + "Twilit Arachnid Armogohma | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Blizzeta") + "Twilit Ice Mass Blizzeta | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Colin_Kidnapped") + "Colin's Kidnapping and the Battle of Eldin Bridge | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Diababa") + "Twilit Parasite Diababa | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("End_Credits_1") + "End Credits (Part 1) | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("End_Credits_2") + "End Credits (Part 2) | ZREO: Second Quest<br/>"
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
        "- " + checkBaseTrackAdded("Stallord") + "Twilit Fossil Stallord | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Ralis") + "Ralis, Prince of the Zoras | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Zant") + "Usurper King Zant | ZREO: Second Quest";
}

ModResult buildCarcoDefaultsGuide(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError*) {
    // Step 1 - Understanding Carco Defaults Mode
    UiGroupDesc group = UI_GROUP_DESC_INIT;
    group.label = "Step 1 - Understanding Carco Defaults Mode";
    group.build = [](ModContext*, UiElementHandle pane, void*, ModError*) -> ModResult {
        g_carcoDefaultsGuideView.checklist = {};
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
            &g_carcoDefaultsGuideView.step1
        );
    };
    check(svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr), "Adding step 1 instructions");

    // Step 2 - Gathering The Base Tracks
    group = UI_GROUP_DESC_INIT;
    group.label = "Step 2 - Gathering The Base Tracks";
    group.build = [](ModContext*, UiElementHandle pane, void*, ModError*) -> ModResult {
        g_carcoDefaultsGuideView.checklist = {};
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
            &g_carcoDefaultsGuideView.step2
        );
    };
    check(svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr), "Adding step 2 instructions");

    // Step 3 - Using Carco Defaults Mode
    group = UI_GROUP_DESC_INIT;
    group.label = "Step 3 - Using Carco Defaults Mode";
    group.build = [](ModContext*, UiElementHandle pane, void*, ModError*) -> ModResult {
        g_carcoDefaultsGuideView.checklist = {};
        return svc_ui->pane_add_rml(mod_ctx, pane,
            "Once you have provided the mod with the filepath to your folder of recordings, you are "
            "ready to use Carco Defaults Mode!<br/><br/>"
            "<b>1)</b> In the Carco Defaults Menu, click the button that says 'Create Carco Defaults'. This "
            "will do two things. Firstly, it will take your recordings and trim them down to the parts "
            "of each song needed by Carco Defaults Mode. Secondly, it will use those trimmed tracks to "
            "create every track that Carco Defaults Mode can make for use in the game.<br/>"
            "<b>2)</b> Once you see the notification that Carco Defaults editing has been completed, click on the "
            "button that says 'Configure Track Replacements'. This will change the Main Music Menu settings "
            "to use the custom tracks created by Carco Defaults. And that's it! Enjoy!",
            &g_carcoDefaultsGuideView.step3
        );
    };
    check(svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr), "Adding step 3 instructions");

    // Checklist
    group = UI_GROUP_DESC_INIT;
    group.label = "Carco Defaults Checklist";
    group.build = [](ModContext*, UiElementHandle pane, void*, ModError*) -> ModResult {
        return svc_ui->pane_add_rml(mod_ctx, pane, buildChecklist().c_str(), &g_carcoDefaultsGuideView.checklist);
    };

    return svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr);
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
    tabs[1].update = [](ModContext*, void*, ModError*) {
        if (g_carcoDefaultsGuideView.checklist == 0) {
            return MOD_OK;
        }

        std::string checklist = buildChecklist();
        return svc_ui->elem_set_rml(mod_ctx, g_carcoDefaultsGuideView.checklist, checklist.c_str());
    };

    UiWindowDesc desc = UI_WINDOW_DESC_INIT;
    desc.tabs = tabs;
    desc.tab_count = 2;
    desc.rcss = "window { max-width: 1200dp; }";
    desc.on_closed = [](ModContext*, UiWindowHandle, void*) {
        g_guide = 0;
        g_carcoDefaultsGuideView = {};
    };

    check(svc_ui->window_push(mod_ctx, &desc, &g_guide), "Pushing guides window");
}

ModResult buildModPanel(ModContext*, UiElementHandle panel, void*, ModError* error) {    
    // Add main music menu button
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Open Main Music Menu";
    control.on_pressed = openMainMenu;
    check(add_control(panel, control), "Adding main menu button");

    // Add music player button
    control = UI_CONTROL_DESC_INIT;
    control.label = "Open Music Player";
    control.on_pressed = openMusicPlayer;
    check(add_control(panel, control), "Adding music player button");

    // Add Carco Defaults button
    control = UI_CONTROL_DESC_INIT;
    control.label = "Carco Defaults";
    control.on_pressed = openCarcoDefaults;
    check(add_control(panel, control), "Adding Carco Defaults button");

    // Add guides button
    control = UI_CONTROL_DESC_INIT;
    control.label = "Guides";
    control.on_pressed = openGuides;
    return add_control(panel, control);
}

ModResult UiHandler::initialize() {
    // Register styles
    check(svc_ui->register_styles_file(mod_ctx, UI_SCOPE_WINDOW, "player.rcss", nullptr), "Registering styles");

    // Build mod panel
    UiModsPanelDesc panel = UI_MODS_PANEL_DESC_INIT;
    panel.build = buildModPanel;
    check(svc_ui->register_mods_panel(mod_ctx, &panel), "Registering mods panel");

    // Build music mod menu tab button
    UiMenuTabDesc menu = UI_MENU_TAB_DESC_INIT;
    menu.label = "Music Mod";
    menu.on_selected = openMainMenu;
    check(svc_ui->register_menu_tab(mod_ctx, &menu, nullptr), "Registering menu tab");

    // Build music player tab button
    menu = UI_MENU_TAB_DESC_INIT;
    menu.label = "Music Player";
    menu.on_selected = openMusicPlayer;
    return svc_ui->register_menu_tab(mod_ctx, &menu, nullptr);
}