#pragma once

#include "../context.hpp"
#include <mods/svc/ui.hpp>

void openMusicPlayer(ModContext*, void* user_data);

class UiHandler {
public:
    ModResult initialize();
    ModResult addControl(UiElementHandle pane, const UiControlDesc& desc);
private:
};

static const UiElementHandle addRow(UiElementHandle parent, const char* style = nullptr, UiRowAlign align = UI_ROW_ALIGN_START) {
    UiRowDesc desc = UI_ROW_DESC_INIT;
    desc.align = align;
    UiElementHandle row{};
    check(svc_ui->pane_add_row(mod_ctx, parent, &desc, &row), "Building row");
    if (style) {
        check(svc_ui->elem_set_class(mod_ctx, row, style, true), "Styling row");
    }

    return row;
}

static const ModResult addRowItem(UiElementHandle pane, UiControlKind kind, const char* label, const char* icon_style, UiPressedFn on_pressed, UiElementHandle* out_elem, UiPredicateFn disabled_func = nullptr) {
        UiControlDesc desc = UI_CONTROL_DESC_INIT;
        desc.kind = kind;
        desc.icon = icon_style;
        desc.label = label;
        if (kind == UI_CONTROL_ICON_BUTTON) {
            desc.on_pressed = on_pressed;
        }
        desc.is_disabled = disabled_func;
        return svc_ui->pane_add_control(mod_ctx, pane, &desc, out_elem);
}

static void do_nothing(ModContext*, void*) {
    return;
}

static void sendToast(const char* title, uint32_t duration, const char* body) {
    UiToastDesc toast = UI_TOAST_DESC_INIT;
    toast.title_rml = title;
    toast.duration_ms = duration;
    toast.body_rml = body;
    check(svc_ui->push_toast(mod_ctx, &toast), "Pushing toast");
}