#pragma once

#include <hookkit/hook.h>

#include <cstdint>

namespace game_console {
enum class Category : uint32_t {
    eDebug = 0,
    eGraphics = 1,
    eConsole = 2,
    eCombat = 3,
    eGame = 4,
    eDefault = 5,
    eNet = 6,
    eSound = 7,
    eGm = 8,
};

enum class Color : uint32_t {
    eDefault = 0,
    eInput = 1,
    eEcho = 2,
    eError = 3,
    eWarning = 4,
    eGlobal = 5,
    eAdmin = 6,
    eHighlight = 7,
    eBackground = 8,
};

using CommandHandler = int32_t (*)(const char* command, const char* arguments);

// command, handler, category, help text (may be null); 0 when the name is taken or too long
HOOKKIT_HOOK_HANDLE(registerCommand, 0x00769100, hookkit::Conv::eCdecl, int32_t, const char*, CommandHandler, Category,
    const char*);
// one line
HOOKKIT_HOOK_HANDLE(write, 0x00765270, hookkit::Conv::eCdecl, void, const char*, Color);
}  // namespace game_console
