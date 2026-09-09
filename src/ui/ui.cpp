#include "ui.hpp"
#include "mods/svc/log.hpp"
#include "mods/svc/ui.h"

IMPORT_SERVICE(UiService, svc_ui);

// Globals
UiWindowHandle g_mainMusicMenu;
static MusicEntryRegistry g_registry;

UiHandler::UiHandler(MusicEntryRegistry registry) {
    g_registry = registry;
}

// I have no idea if this callback stuff is actually gonna work lol. Haven't done much with callbacks
static ModResult buildInitialPanelCallback(ModContext*, UiElementHandle panel, void* user_data, ModError* error) {
    mods::log::debug("initial panel callback");
    auto* self = static_cast<UiHandler*>(user_data);
    return self->buildInitialPanel(mod_ctx, panel, user_data, error);
}

static void onOpenMainMenuCallback(ModContext* mod_ctx, void* user_data) {
    auto* self = static_cast<UiHandler*>(user_data);
    self->onOpenMainMenu();
}

static ModResult buildAreasTabCallback(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    mods::log::debug("build areas tab callback");
    auto* self = static_cast<UiHandler*>(user_data);
    return self->buildAreasTab(mod_ctx, window, left, right, user_data, error);
}

// Specific option type helpers
void add_control(UiElementHandle pane, const UiControlDesc& desc) {
    svc_ui->pane_add_control(mod_ctx, pane, &desc, nullptr);
}

void add_setting(UiElementHandle pane, const char* label, ConfigVarHandle cvar, const char* help, UiControlKind kind, int64_t min = 0, int64_t max = 10000000 /* might need to change this*/) {
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = kind;
    control.label = label;
    control.help_rml = help;
    control.binding = UI_BINDING_CONFIG_VAR;
    control.config_var = cvar;
    control.min = min;
    control.max = max;
    add_control(pane, control);
}

void UiHandler::initialize() {
    mods::log::debug("initializing ui");
    UiModsPanelDesc panelDesc = UI_MODS_PANEL_DESC_INIT;
    panelDesc.build = &buildInitialPanelCallback;
    panelDesc.user_data = this;
    svc_ui->register_mods_panel(mod_ctx, &panelDesc);
}

ModResult UiHandler::buildInitialPanel(ModContext*, UiElementHandle panel, void* user_data, ModError*) {
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = "Open Main Music Menu";
    control.user_data = this;
    control.on_pressed = &onOpenMainMenuCallback;
    add_control(panel, control);

    return MOD_OK;
}

void on_main_menu_close(ModContext*, UiWindowHandle, void*) {
    g_mainMusicMenu = 0;
}

void UiHandler::onOpenMainMenu() {
    if (g_mainMusicMenu != 0) {
        return;
    }

    mods::log::debug("opening main menu");

    UiTabDesc tabs[1] = {UI_TAB_DESC_INIT};
    mods::log::debug("adding title");
    tabs[0].title = "Areas";
    mods::log::debug("adding user data");
    tabs[0].user_data = this;
    mods::log::debug("adding build function");
    tabs[0].build = &buildAreasTabCallback;
    // tabs[1].title = "Dungeons";
    // // tabs[1].build;
    // tabs[1].user_data = this;
    // tabs[2].title = "Bosses";
    // // tabs[2].build;
    // tabs[2].user_data = this;
    // tabs[3].title = "Cutscenes";
    // // tabs[3].build;
    // tabs[3].user_data = this;
    // tabs[4].title = "Misc";
    // // tabs[4].build;
    // tabs[4].user_data = this;

    UiWindowDesc desc = UI_WINDOW_DESC_INIT;
    desc.tabs = tabs;
    desc.tab_count = 1;
    desc.on_closed = on_main_menu_close;

    mods::log::debug("pushing window");
    if (svc_ui->window_push(mod_ctx, &desc, &g_mainMusicMenu) != MOD_OK) {
        mods::log::debug("failed to open main menu");
        // svc_log->error(mod_ctx, "failed to open AO controls window");
        // svc_log->error(mod_ctx, "failed to open main music menu");
    }
}

void addOptions(UiElementHandle right, MusicEntryRegistry::Entry& musicEntry) {
    mods::log::debug("adding options");
    add_setting(right, "Play Original", musicEntry.cvars_p->playOriginalTrack,
                         "Toggles track to play", UI_CONTROL_TOGGLE);
    add_setting(right, "Custom Track Filepath", musicEntry.cvars_p->trackFilepath,
                             "Filepath to custom song file", UI_CONTROL_FILE_PICKER);
    add_setting(right, "Volume", musicEntry.cvars_p->volume,
                         "Song volume", UI_CONTROL_NUMBER, 0, 100);
    add_setting(right, "Loop Start Pos (Ms)", musicEntry.cvars_p->loopStartPosMs,
                         "Position for loops to start at", UI_CONTROL_NUMBER);
    add_setting(right, "Fade-In Duration (Ms)", musicEntry.cvars_p->fadeInDurationMs,
                         "How long fade-in will last", UI_CONTROL_NUMBER);
    add_setting(right, "Fade-Out Duration (Ms)", musicEntry.cvars_p->fadeOutDurationMs,
                         "How long fade-out will last", UI_CONTROL_NUMBER);
}

ModResult build_area_group(ModContext*, UiElementHandle pane, void* user_data, ModError*) {
    mods::log::debug("building area group");
    auto* musicEntry = static_cast<MusicEntryRegistry::Entry*>(user_data);
    addOptions(pane, *musicEntry);
    return MOD_OK;
}

void addSections(UiElementHandle left, UiElementHandle right, const char* track_name, MusicEntryRegistry::Entry* musicEntry) {
    mods::log::debug("adding section");
    // svc_ui->pane_add_section(mod_ctx, left, track_name);
    // UiGroupDesc group = UI_GROUP_DESC_INIT;
    // group.label = musicEntry->name;
    // group.user_data = musicEntry;
    // group.build = build_area_group;
    // const auto result = svc_ui->pane_add_group(mod_ctx, left, right, &group, nullptr);
    // addOptions(right, *musicEntry);
    add_setting(left, "Play Original", musicEntry->cvars_p->playOriginalTrack,
                         "Toggles track to play", UI_CONTROL_TOGGLE);
}

ModResult UiHandler::buildAreasTab(ModContext*, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error) {
    mods::log::debug("building area sections");
    for (size_t i = 0; i < 20; i++) {
        addSections(left, right, g_registry.entryInterface[i].name, &g_registry.entryInterface[i]);
    }

    return MOD_OK;
}