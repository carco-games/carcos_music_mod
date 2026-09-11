#include "ui.hpp"
#include "mods/svc/log.hpp"
#include "mods/svc/ui.h"

IMPORT_SERVICE(UiService, svc_ui);

// Globals
UiWindowHandle g_mainMusicMenu;
UiWindowHandle g_musicPlayer;

static ModResult buildInitialPanelCallback(ModContext*, UiElementHandle panel, void* user_data, ModError* error) {
    auto* self = static_cast<UiHandler*>(user_data);
    return self->buildInitialPanel(mod_ctx, panel, user_data, error);
}

static void onOpenMainMenuCallback(ModContext*, void* user_data) {
    auto* self = static_cast<UiHandler*>(user_data);
    self->onOpenMainMenu();
}

static void onOpenMusicPlayerCallback(ModContext*, void* user_data) {
    auto* self = static_cast<UiHandler*>(user_data);
    self->onOpenMusicPlayer();
}

static ModResult buildAreasTabCallback(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    mods::log::debug("build areas tab callback");
    auto* self = static_cast<UiHandler*>(user_data);
    return self->buildAreasTab(mod_ctx, window, left, right, user_data, error);
}

static ModResult buildDungeonsTabCallback(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    auto* self = static_cast<UiHandler*>(user_data);
    return self->buildDungeonsTab(mod_ctx, window, left, right, user_data, error);
}

static ModResult buildBossesTabCallback(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    auto* self = static_cast<UiHandler*>(user_data);
    return self->buildBossesTab(mod_ctx, window, left, right, user_data, error);
}

static ModResult buildCutscenesTabCallback(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    auto* self = static_cast<UiHandler*>(user_data);
    return self->buildCutscenesTab(mod_ctx, window, left, right, user_data, error);
}

static ModResult buildMiscTabCallback(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    auto* self = static_cast<UiHandler*>(user_data);
    return self->buildMiscTab(mod_ctx, window, left, right, user_data, error);
}

// Specific option type helpers
ModResult add_control(UiElementHandle pane, const UiControlDesc& desc) {
    return svc_ui->pane_add_control(mod_ctx, pane, &desc, nullptr);
}

ModResult add_setting(UiElementHandle pane, const char* label, ConfigVarHandle cvar, const char* help, UiControlKind kind, int64_t min = 0, int64_t max = 10000000 /* might need to change this*/) {
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = kind;
    control.label = label;
    control.help_rml = help;
    control.binding = UI_BINDING_CONFIG_VAR;
    control.config_var = cvar;
    control.min = min;
    control.max = max;
    return add_control(pane, control);
}

ModResult UiHandler::initialize() {
    mods::log::debug("initializing ui");
    UiModsPanelDesc panelDesc = UI_MODS_PANEL_DESC_INIT;
    panelDesc.user_data = this;
    panelDesc.build = &buildInitialPanelCallback;
    return svc_ui->register_mods_panel(mod_ctx, &panelDesc);
}

ModResult UiHandler::buildInitialPanel(ModContext*, UiElementHandle panel, void* user_data, ModError* error) {
    ModResult result;
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Open Main Music Menu";
    control.user_data = this;
    control.on_pressed = &onOpenMainMenuCallback;
    result = add_control(panel, control);
    if (result != MOD_OK) {
        mods::set_error(error, result, "Failed to add music menu button");
    }

    control.label = "Open Music Player";
    control.on_pressed = &onOpenMusicPlayerCallback;
    result = add_control(panel, control);
    if (result != MOD_OK) {
        mods::set_error(error, result, "Failed to add music player menu button");
    }

    return result;
}

void on_main_menu_close(ModContext*, UiWindowHandle, void*) {
    g_mainMusicMenu = 0;
}

void UiHandler::onOpenMainMenu() {
    if (g_mainMusicMenu != 0) {
        return;
    }

    mods::log::debug("opening main menu");

    UiTabDesc tabs[5] = {UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT};
    tabs[0].title = "Areas";
    tabs[0].user_data = this;
    tabs[0].build = &buildAreasTabCallback;
    tabs[1].title = "Dungeons";
    tabs[1].user_data = this;
    tabs[1].build = &buildDungeonsTabCallback;
    tabs[2].title = "Bosses";
    tabs[2].user_data = this;
    tabs[2].build = &buildBossesTabCallback;
    tabs[3].title = "Cutscenes";
    tabs[3].user_data = this;
    tabs[3].build = &buildCutscenesTabCallback;
    tabs[4].title = "Misc";
    tabs[4].user_data = this;
    tabs[4].build = &buildMiscTabCallback;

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

void UiHandler::onOpenMusicPlayer() {
    if (g_musicPlayer != 0) {
        return;
    }

    UiTabDesc tabs[1] = {UI_TAB_DESC_INIT};
    tabs[0].title = "Music Player";
}

ModResult add_options(UiElementHandle right, MusicEntryRegistry::Entry& musicEntry, ModError* error) {
    mods::log::debug("adding options");
    ModResult result;
    result = add_setting(right, "Play Original", musicEntry.cvars_p->playOriginalTrack,
                         "Toggles track to play", UI_CONTROL_TOGGLE);
    if (result == MOD_OK) {
        result = add_setting(right, "Custom Track Filepath", musicEntry.cvars_p->trackFilepath,
                                "Filepath to custom song file", UI_CONTROL_FILE_PICKER);
    }
    if (result == MOD_OK) {
        result = add_setting(right, "Volume", musicEntry.cvars_p->volume,
                            "Song volume", UI_CONTROL_NUMBER, 0, 100);
    }
    if (result == MOD_OK) {
        result = add_setting(right, "Loop Start Pos (Ms)", musicEntry.cvars_p->loopStartPosMs,
                            "Position for loops to start at", UI_CONTROL_NUMBER);
    }
    if (result == MOD_OK) {
        result = add_setting(right, "Fade-In Duration (Ms)", musicEntry.cvars_p->fadeInDurationMs,
                            "How long fade-in will last", UI_CONTROL_NUMBER);
    }
    if (result == MOD_OK) {
        result = add_setting(right, "Fade-Out Duration (Ms)", musicEntry.cvars_p->fadeOutDurationMs,
                            "How long fade-out will last", UI_CONTROL_NUMBER);
    }

    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to register music entry settings");
    }

    return result;
}

ModResult build_area_group(ModContext*, UiElementHandle pane, void* user_data, ModError* error) {
    mods::log::debug("building area group");
    auto* musicEntry = static_cast<MusicEntryRegistry::Entry*>(user_data);
    return add_options(pane, *musicEntry, error);
}

ModResult add_section(UiElementHandle group_pane, UiElementHandle options_pane, const char* track_name, MusicEntryRegistry::Entry* musicEntry, ModError* error) {
    ModResult result;
    mods::log::debug("adding section");
    result = svc_ui->pane_add_section(mod_ctx, group_pane, track_name);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to add section header");
    }
    UiGroupDesc group = UI_GROUP_DESC_INIT;
    group.label = musicEntry->name;
    group.user_data = musicEntry;
    group.build = build_area_group;
    return svc_ui->pane_add_group(mod_ctx, group_pane, options_pane, &group, nullptr);
}

struct boss_entry_data_packet {
    MusicEntryRegistry* registry;
    size_t initialIdx;
    size_t numOfPhases;
};
static boss_entry_data_packet g_entryDataPacket;

ModResult build_bosses_group(ModContext*, UiElementHandle pane, void* user_data, ModError* error) {
    ModResult result;
    boss_entry_data_packet* packet = static_cast<boss_entry_data_packet*>(user_data);
    for (size_t i = packet->initialIdx; i < packet->initialIdx + packet->numOfPhases; i++) {
        result = add_options(pane, packet->registry->entryInterface[i], error);
        if (result != MOD_OK) {
            return mods::set_error(error, result, "Failed to add boss phase entry options");
        }
    }

    return MOD_OK;
}

ModResult UiHandler::addBossSection(UiElementHandle group_pane, UiElementHandle options_pane, size_t initial_idx,
                                    size_t num_of_phases, ModError* error) {
    ModResult result;
    const char* boss_name = registry->entryInterface[initial_idx].baseName;
    result = svc_ui->pane_add_section(mod_ctx, group_pane, boss_name);
    if (result != MOD_OK) {
        return mods::set_error(error, result, "Failed to add boss section header");
    }

    UiGroupDesc group = UI_GROUP_DESC_INIT;
    group.label = boss_name;
    g_entryDataPacket.registry = registry;
    g_entryDataPacket.initialIdx = initial_idx;
    g_entryDataPacket.numOfPhases = num_of_phases;
    group.user_data = &g_entryDataPacket;
    group.build = build_bosses_group;
    return svc_ui->pane_add_group(mod_ctx, group_pane, options_pane, &group, nullptr);
}

ModResult UiHandler::buildAreasTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;
    for (size_t i = 0; i < registry->musicEntries->getAreaEntriesNum(); i++) {
        result = add_section(left, right, registry->entryInterface[i].name, &registry->entryInterface[i], error);
        if (result != MOD_OK) {
            return mods::set_error(error, result, "Failed to build areas tab");
        }
    }

    return result;
}

ModResult UiHandler::buildDungeonsTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;
    size_t areaEntriesNum = registry->musicEntries->getAreaEntriesNum();
    size_t dungeonEntriesNum = registry->musicEntries->getDungeonEntriesNum();
    for (size_t i = areaEntriesNum; i < areaEntriesNum + dungeonEntriesNum; i++) {
        result = add_section(left, right, registry->entryInterface[i].name, &registry->entryInterface[i], error);
        if (result != MOD_OK) {
            return mods::set_error(error, result, "Failed to build dungeons tab");
        }
    }

    return result;
}

ModResult UiHandler::buildBossesTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;
    size_t areaEntriesNum = registry->musicEntries->getAreaEntriesNum();
    size_t dungeonEntriesNum = registry->musicEntries->getDungeonEntriesNum();

    for (size_t j = 0; j < registry->musicEntries->bosses.numOfPhasesPerBoss.size(); j++) {
        size_t initial_idx = (areaEntriesNum + dungeonEntriesNum) +
            (j * registry->musicEntries->bosses.numOfPhasesPerBoss[j - 1]);
        result = addBossSection(left, right, initial_idx, registry->musicEntries->bosses.numOfPhasesPerBoss[j], error);
        if (result != MOD_OK) {
            return mods::set_error(error, result, "Failed to build bosses tab");
        }
    }

    return result;
}

ModResult UiHandler::buildCutscenesTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;

    return result;
}

ModResult UiHandler::buildMiscTab(ModContext*, UiWindowHandle, UiElementHandle left, UiElementHandle right, void*, ModError* error) {
    ModResult result;

    return result;
}