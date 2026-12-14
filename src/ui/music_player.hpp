#pragma once

#include <mods/svc/ui.hpp>

struct MusicPlayerView {
    UiElementHandle file{}, format{}, error{}, time{}, progress{}, next{};
};

enum class Control {
    /* 0x00 */ Restart,
    /* 0x01 */ Play,
    /* 0x02 */ Pause,
    /* 0x03 */ Stop,
    /* 0x04 */ Next,
    /* 0x05 */ Position,
    /* 0x06 */ Seek,
    /* 0x07 */ Choose,
    /* 0x08 */ AddFile,
    /* 0x09 */ AddFolder,
    /* 0x0A */ Library,
    /* 0x0B */ Volume,
    /* 0x0C */ Pitch,
    /* 0x0D */ Fade,
    /* 0x0E */ Loop,
    /* 0x0F */ Duck,
    /* 0x10 */ ClearQueue,
    /* 0x11 */ ClearHistory,
};

ModResult buildPlayer(ModContext* mod_ctx, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* user_data, ModError* error);
ModResult updateMusicPlayerView(ModContext*, void* data, ModError*);
void updateMusicPlayer();
bool checkMpDuck();