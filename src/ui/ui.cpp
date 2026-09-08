#include "ui.hpp"

IMPORT_SERVICE(UiService, svc_ui);

// Globals
UiWindowHandle g_mainMusicMenu;
static MusicEntryRegistry* g_registry;

UiHandler::UiHandler(MusicEntryRegistry* registry) {
    g_registry = registry;
}

void UiHandler::initialize() {
    UiModsPanelDesc panelDesc = UI_MODS_PANEL_DESC_INIT;
    panelDesc.build = &UiHandler::buildInitialPanelCallback;
    panelDesc.user_data = this;
    svc_ui->register_mods_panel(mod_ctx, &panelDesc);
}

void UiHandler::addControl(UiElementHandle pane, const UiControlDesc& desc) {
    auto result = svc_ui->pane_add_control(mod_ctx, pane, &desc, nullptr);
    if (result != MOD_OK) {
        svc_log->info(mod_ctx, "failed to add UI control");
    }
}

// I have no idea if this callback stuff is actually gonna work lol. Haven't done much with callbacks
ModResult UiHandler::buildInitialPanelCallback(ModContext* mod_ctx, UiElementHandle panel, void* user_data, ModError* error) {
    auto* self = static_cast<UiHandler*>(user_data);
    return self->buildInitialPanel(mod_ctx, panel, user_data, error);
}

ModResult UiHandler::buildInitialPanel(ModContext*, UiElementHandle panel, void* user_data, ModError*) {
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_GROUP;
    control.label = "Open Main Music Menu";
    control.on_pressed = &UiHandler::onOpenMainMenuCallback;
    control.user_data = this;

    return MOD_OK;
}

void UiHandler::onOpenMainMenuCallback(ModContext* mod_ctx, void* user_data) {
    auto* self = static_cast<UiHandler*>(user_data);
    self->onOpenMainMenu();
}

void UiHandler::onOpenMainMenu() {
    if (g_mainMusicMenu != 0) {
        return;
    }

    UiTabDesc tabs[] = {UI_TAB_DESC_INIT, UI_TAB_DESC_INIT, UI_TAB_DESC_INIT,
                        UI_TAB_DESC_INIT, UI_TAB_DESC_INIT};
    tabs[0].title = "Areas";
    tabs[0].build = &UiHandler::buildAreasTabCallback;
    tabs[0].user_data = this;
    tabs[1].title = "Dungeons";
    tabs[1].build;
    tabs[1].user_data = this;
    tabs[2].title = "Bosses";
    tabs[2].build;
    tabs[2].user_data = this;
    tabs[3].title = "Cutscenes";
    tabs[3].build;
    tabs[3].user_data = this;
    tabs[4].title = "Misc";
    tabs[4].build;
    tabs[4].user_data = this;

    UiWindowDesc desc = UI_WINDOW_DESC_INIT;
    desc.tabs = tabs;
    desc.tab_count = 5;

    if (svc_ui->window_push(mod_ctx, &desc, &g_mainMusicMenu) != MOD_OK) {
        svc_log->error(mod_ctx, "failed to open main music menu");
    }
}

// Specific option type helpers
namespace Options {
void add_control(UiElementHandle pane, const UiControlDesc& desc) {
    svc_ui->pane_add_control(mod_ctx, pane, &desc, nullptr);
}

void add_setting(UiElementHandle pane, const char* label, ConfigVarHandle cvar,
                const char* help, UiControlKind kind, int64_t min = 0,
                int64_t max = 10000000 /* might need to change this*/) {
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
}

void addOptions(UiElementHandle right, MusicEntryRegistry::Entry musicEntry) {
    Options::add_setting(right, "Play Original", musicEntry.cvars_p->playOriginalTrack,
                         "Toggles track to play", UI_CONTROL_TOGGLE);
    Options::add_setting(right, "Custom Track Filepath", musicEntry.cvars_p->trackFilepath,
                             "Filepath to custom song file", UI_CONTROL_FILE_PICKER);
    Options::add_setting(right, "Volume", musicEntry.cvars_p->volume,
                         "Song volume", UI_CONTROL_NUMBER, 0, 100);
    Options::add_setting(right, "Loop Start Pos (Ms)", musicEntry.cvars_p->loopStartPosMs,
                         "Position for loops to start at", UI_CONTROL_NUMBER);
    Options::add_setting(right, "Fade-In Duration (Ms)", musicEntry.cvars_p->fadeInDurationMs,
                         "How long fade-in will last", UI_CONTROL_NUMBER);
    Options::add_setting(right, "Fade-Out Duration (Ms)", musicEntry.cvars_p->fadeOutDurationMs,
                         "How long fade-out will last", UI_CONTROL_NUMBER);
}

void addSections(UiElementHandle left, UiElementHandle right, const char* track_name,
                 MusicEntryRegistry::Entry musicEntry) {
    svc_ui->pane_add_section(mod_ctx, left, track_name);
    addOptions(right, musicEntry);
}

ModResult buildAreasTabCallback(ModContext* mod_ctx, UiWindowHandle window, UiElementHandle left,
                                UiElementHandle right, void* user_data, ModError* error) {
    auto* self = static_cast<UiHandler*>(user_data);
    return self->buildAreasTab(mod_ctx, window, left, right, user_data, error);
}

ModResult buildAreasTab(ModContext*, UiWindowHandle, UiElementHandle left,
                        UiElementHandle right, void*, ModError*) {
    for (size_t i = 0; i < 20; i++) {
        addSections(left, right, g_registry->entryInterface[i].name, g_registry->entryInterface[i]);
    }
}