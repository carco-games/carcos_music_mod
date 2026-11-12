#include "ui.hpp"
#include "../config/config.hpp"
#include "../audio/audio_handler.hpp"
#include "../defaults/carco_defaults.hpp"
#include "music_player.hpp"
#include <mods/svc/file.hpp>

IMPORT_SERVICE(UiService, svc_ui);

// Globals
UiHandler* g_ui;
UiWindowHandle g_mainMusicMenu;
UiWindowHandle g_musicPlayer;
UiWindowHandle g_carcoDefaults;
UiWindowHandle g_guide;
Folder g_baseTracksFolder;
bool g_carcoDefaultCreationReady = false;
bool g_canSetCarcoDefaults = false;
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

void picked_folder(ModContext*, ModResult result, const char* const* locations, uint32_t count, const char* error, void* data) {
    Folder folder{};
    check(svc_file->list(mod_ctx, locations[0], listed, &folder), "Reading folder");
    std::sort(folder.entries.begin(), folder.entries.end(),
        [](const Entry& a, const Entry& b) { return a.name < b.name; });
    folder.folderPath = std::string(locations[0]);
    g_baseTracksFolder = folder;
    last_file_location = folder.folderPath;
    g_ui->getConfigHandler()->setBaseTracksFolderPath(folder.folderPath);
    g_carcoDefaultCreationReady = checkBaseTracksFolder(g_baseTracksFolder);

    if (!g_carcoDefaultCreationReady) {
        mods::log::debug("Missing Defaults");
        // Send toast warning that not all needed audio tracks for Carco defaults are present
    }

    g_picking = false;
}

void choose_folder(ModContext*, void*) {
    FilePickOptions options = FILE_PICK_OPTIONS_INIT;
    options.default_location = last_file_location.empty() ? nullptr : last_file_location.c_str();
    auto* data = reinterpret_cast<void*>(static_cast<uintptr_t>(2));
    svc_file->pick_folder(mod_ctx, &options, picked_folder, data);
    g_picking = true;
}

void callCreateCarcoDefaults(ModContext*, void* data) {
    g_canSetCarcoDefaults = createCarcoDefaults(g_baseTracksFolder);
}

bool checkCarcoDefaultCreationReady(ModContext*, void* data) {
    return g_carcoDefaultCreationReady;
}

void setCarcoDefaultsMode(ModContext*, void* data) {
    setCarcoDefaults(g_ui->getConfigHandler());
}

bool checkCarcoDefaultsMode(ModContext*, void* data) {
    return checkCarcoDefaultsExist();
}

ModResult buildCarcoDefaultsTab(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    // Check if Carco Defaults folder has necessary base tracks
    Folder folder{};
    folder.folderPath = g_ui->getConfigHandler()->getBaseTracksFolderPath();
    g_carcoDefaultCreationReady = checkBaseTracksFolder(folder);

    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Set Base Tracks Folder";
    control.help_rml = "Path to folder containing required audio files for Carco Defaults";
    control.on_pressed = choose_folder;
    ModResult result = add_control(left, control);
    if (result != MOD_OK) {
        return result;
    }

    control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Create Carco Defaults";
    control.help_rml = "Create WAV files for use in Carco Defaults mode (Should only need to be done once)";
    control.on_pressed = callCreateCarcoDefaults;
    control.is_disabled = checkCarcoDefaultCreationReady;
    result = add_control(left, control);
    if (result != MOD_OK) {
        return result;
    }

    control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Enable Carco Defaults Mode";
    control.help_rml = "Turn on Carco Defaults Mode";
    control.on_pressed = setCarcoDefaultsMode;
    control.is_disabled = checkCarcoDefaultsMode;
    return add_control(left, control);
}

void on_main_menu_close(ModContext*, UiWindowHandle, void*) {
    g_mainMusicMenu = 0;
}

void openMainMenu(ModContext*, void* user_data) {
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
        mods::log::debug(exception.what());
    }
}

void on_carco_defaults_close(ModContext*, UiWindowHandle, void*) {
    g_carcoDefaults = 0;
}

void openCarcoDefaults(ModContext*, void* user_data) {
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

void on_guide_close(ModContext*, UiWindowHandle, void*) {
    g_guide = 0;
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
        "<b>How To Replace A Track:</b><br/>"
        "1) Find the track you want to replace in the Main Music Menu<br/>"
        "2) Set the 'Custom Track Filepath' to the song you want to use<br/>"
        "3) Set any other customizations you would like to<br/>"
        "4) Turn 'Play Original' to <b>Off</b>"
        "5) Your custom track will now play instead of the original!<br/>";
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
        "<b>How To Set A Loop</b><br/>"
        "1) Find the track you want to loop in the Main Music Menu<br/>"
        "2) Set 'Loop Start Pos (Ms)' to the millisecond position you want "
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
        "<b>Setting Fade-Ins and Fade-Outs:</b><br/>"
        "1) Find the track you want to fade in the Main Music Menu<br/>"
        "2) Set 'Fade-In/Out Duration (Ms)' to the millisecond duration "
        "of your desired fade<br/>"
        "3) Any time your custom song plays, the fade will be applied accordingly!<br/><br/>"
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
        "The following is my personal process for creating a clean loop<br/>"
        "1) Open an audio editing software such as Audacity and put the "
        "song to be edited on the track<br/>"
        "2) Determine the millisecond starting position of the loop<br/>"
        "3) Take a portion of the song prior to and ending at the starting loop position. "
        "Copy the clip to a second track<br/>"
        "4) Place a fade-in effect on the clip<br/>"
        "5) Place a fade-out effect at the end of the original track<br/>"
        "6) Place the clip wherever you see fit around the end of the song<br/>"
        "7) Export the new song wherever you want to keep your custom songs<br/><br/>"
        "The end result should essentially be that your song crossfades into the "
        "starting loop position<br/><b>Don't forget to set the loop start position "
        "in the Main Music Menu of the mod!</b>";
    result = add_control(left, control);
    if (result != MOD_OK) {
        return result;
    }
}

std::string checkBaseTrackAdded(std::string name) {
    std::string folderpath = g_ui->getConfigHandler()->getBaseTracksFolderPath();
    if (folderpath == "") {
        return "";
    }

    if (checkBaseTrackExists(name, folderpath)) {
        return "✓ " + name + " | ";
    }

    return "";
}

UiElementHandle carcoDefaultsStep1Elem = 0;
UiElementHandle carcoDefaultsStep2Elem = 0;
UiElementHandle carcoDefaultsStep3Elem = 0;
UiElementHandle carcoDefaultsChecklistElem = 0;

ModResult buildCarcoDefaultsGuide(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError*) {
    // Step 1 - Understanding Carco Defaults Mode
    UiGroupDesc group = UI_GROUP_DESC_INIT;
    group.label = "Step 1 - Understanding Carco Defaults Mode";
    group.build = [](ModContext*, UiElementHandle pane, void*, ModError*) -> ModResult {
        return svc_ui->pane_add_rml(mod_ctx, pane,
            "Carco Defaults Mode is how you can set your game to use replacement tracks "
            "that I have personally curated! However, this mod does so without providing the base "
            "music asset files. <b>This mod cannot and will not provide any raw audio assets!</b>"
            "There are multiple reasons why that is the case, but I still wanted to make a way to "
            "enjoy modern arrangements of this game's music with as little work from the user as possible.<br/>"
            "So I developed an audio editing system that will be able to take specific songs that you provide "
            "to the mod and edit them in all necessary ways for them to fit seamlessly into the game! "
            "This guide will walk you through the entire process of setting up everything the mod "
            "needs to make Carco Defaults Mode work!<br/>"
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
            "for Carco Defaults Mode.<br/>"
            "1) Create a folder on your device where you will store the base tracks. The folder can "
            "be named whatever you would like.<br/>"
            "2) At the bottom of this guide is a checklist of songs that Carco Defaults Mode can "
            "edit. <b>There is no minimum requirement.</b> You can prepare as many base tracks as "
            "you would like and Carco Defaults Mode will edit whichever songs you provide.<br/>"
            "3) You will need to get a clean recording of each song that you would like to use. "
            "My recommendation is to use Audacity. It is free and has plenty of guides on how to record "
            "your device's audio. But you can get the recordings however you would like!<br/>"
            "4) I recommend recording a couple of seconds of silence before each song, along with "
            "padding at the end of the song. The end padding can be silence or whatever other audio occurs "
            "after the song. My editing system will find the first audible millisecond "
            "of the song and trim the track from there to a predefined end position. <b>Not following "
            "this step could result in unexpected audio being used by the mod.</b><br/>"
            "5) Once you have your recording, save it as an audio file (.wav, .ogg, etc.) in the folder "
            "from step 1 of this section. <b>The name of the recordings MUST match the checklist EXACTLY!</b></br>"
            "6) Open the Carco Defaults menu from the mod's initial menu and set the base tracks folder "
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
            "Once you have provided the mod with the filepath to you folder of recordings, you are "
            "ready to use Carco Defaults Mode!<br/>"
            "1) In the Carco Defaults Menu, click the button that says 'Create Carco Defaults'. This "
            "will do two things. Firstly, it will take your recordings and trim them down to the parts "
            "of each song needed by Carco Defaults Mode. Secondly, it will use those trimmed tracks to "
            "create every track that Carco Defaults Mode can make for use in the game.<br/>"
            "2) Your game will likely look frozen, but don't panic! The mod is simply performing all the "
            "track editing operations. You should still be able to hear sound effects from the game.<br/>"
            "3) Once you see the notification that Carco Defaults editing has been completed, click on the "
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
        return svc_ui->pane_add_rml(mod_ctx, pane, "", &carcoDefaultsChecklistElem);
    };
    result = svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr);
    if (result != MOD_OK) {
        return result;
    }
}

ModResult updateCarcoDefaultsChecklist(ModContext*, void*, ModError*) {
    std::string checklist =
        "The checklist below lists out every song that Carco Defaults can edit. The format is:<br/>"
        "'Name you should give your recording' | 'Original song name' | 'Artist'<br/>"
        "Once you have set the base tracks folder in the Carco Defaults menu, a checkmark will "
        "appear beside each song you have already added in the folder!<br/><br/>"
        "- " + checkBaseTrackAdded("Armogohma") + "Twilit Arachnid Armogohma | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Blizzeta") + "Twilit Ice Mass Blizzeta | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Diababa") + "Twilit Parasite Diababa | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Faron_Light_Spirit") + "Light Spirit's Message | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Faron_Woods") + "Faron Woods | ZREO: Second Quest"
        "- " + checkBaseTrackAdded("Fyrus") + "Twilight Princess: Fyrus Orchestral Arrangement | The Noble Demon<br/>"
        "- " + checkBaseTrackAdded("Ganon") + "Throne of the Demon Thief (Part 2) | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Ganondorf") + "Dark Lord Ganondorf | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Gerudo_Desert") + "Gerudo Desert | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Hidden_Village") + "Hidden Village | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("History_Of_Light_And_Shadow") + "History of Light and Shadow | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Hyrule_Castle") + "Hyrule Castle | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Ilia") + "Ilia | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Into_The_Twilight") + "Into the Twilight | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Kakariko_Village") + "Kakariko Village | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Lake_Hylia") + "Lake Hylia | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Midna") + "Midna | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Midnas_Lament") + "Midna's Lament | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Morpheel") + "Twilit Dragon Argorok | ZREO: Second Quest (Both bosses use essentially the same song)<br/>"
        "- " + checkBaseTrackAdded("Ook") + "Ook and the Boomerang | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Puppet_Zelda") + "Throne of the Demon Thief (Part 1) | ZREO: Second Quest<br/>"
        "- " + checkBaseTrackAdded("Ralis") + "Ralis, Prince of the Zoras | ZREO: Second Quest";
    return svc_ui->elem_set_rml(mod_ctx, carcoDefaultsChecklistElem, checklist.c_str());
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
    
}

ModResult UiHandler::initialize(ConfigHandler* config_handler, AudioHandler* audio_handler) {
    configHandler = config_handler;
    audioHandler = audio_handler;
    g_ui = this;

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

AudioHandler* getAudio() {
    return g_ui->getAudioHandler();
}