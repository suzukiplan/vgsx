#include <pthread.h>
#include <SDL.h>
#include <unistd.h>
#include <ctype.h>
#include <cstdio>
#include <iostream>
#include <fstream>
#include <chrono>
#include <thread>
#include "../common/frame_pacer.hpp"
#include "../common/display_upload.hpp"
#include <cstring>
#include <vector>
#include <memory>
#include <mutex>
#define VGSX_PLUGIN_HOST
#include "vgsx_plugin.h"
#include "vgsx.h"
#include "midi_host.hpp"
#include "../../lib/vgs_keycodes.h"
#include "../../src/crt_helper.hpp"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../common/stb_image_write.h"

// Guest I/O callbacks can call back into the host while tick holds this lock.
static std::recursive_mutex soundMutex;
using SoundLock = std::lock_guard<std::recursive_mutex>;
static int pendingMouseScrollV = 0;
static int pendingMouseScrollH = 0;
static uint32_t windowOptions = 0;
static bool unsavedChanges = false;
static bool quitRequested = false;
static bool enableCrtFilter = false;
static crt_helper::Filter crtFilter;
static constexpr int kDisplayScale2x = 2;

enum class YmAnalogOption {
    Off,
    Clean,
    Subtle,
    Real,
    Re1e,
    Warm,
};

static int getSwitchIndexFromKeycode(SDL_Keycode keycode)
{
    switch (keycode) {
        case SDLK_0: return 0;
        case SDLK_1: return 1;
        case SDLK_2: return 2;
        case SDLK_3: return 3;
        case SDLK_4: return 4;
        case SDLK_5: return 5;
        case SDLK_6: return 6;
        case SDLK_7: return 7;
        case SDLK_8: return 8;
        case SDLK_9: return 9;
    }
    return -1;
}

static void updateKeyboard()
{
    static constexpr struct { VGSK key; SDL_Scancode scan; } mapping[] = {
        {VGSK_0, SDL_SCANCODE_0},
        {VGSK_1, SDL_SCANCODE_1},
        {VGSK_2, SDL_SCANCODE_2},
        {VGSK_3, SDL_SCANCODE_3},
        {VGSK_4, SDL_SCANCODE_4},
        {VGSK_5, SDL_SCANCODE_5},
        {VGSK_6, SDL_SCANCODE_6},
        {VGSK_7, SDL_SCANCODE_7},
        {VGSK_8, SDL_SCANCODE_8},
        {VGSK_9, SDL_SCANCODE_9},
        {VGSK_A, SDL_SCANCODE_A},
        {VGSK_ADD, SDL_SCANCODE_KP_PLUS},
        {VGSK_APOSTROPHE, SDL_SCANCODE_APOSTROPHE},
        {VGSK_APPS, SDL_SCANCODE_APPLICATION},
        {VGSK_B, SDL_SCANCODE_B},
        {VGSK_BACK, SDL_SCANCODE_BACKSPACE},
        {VGSK_BACKSLASH, SDL_SCANCODE_BACKSLASH},
        {VGSK_C, SDL_SCANCODE_C},
        {VGSK_CALCULATOR, SDL_SCANCODE_CALCULATOR},
        {VGSK_CAPITAL, SDL_SCANCODE_CAPSLOCK},
        {VGSK_COMMA, SDL_SCANCODE_COMMA},
        {VGSK_CONVERT, SDL_SCANCODE_INTERNATIONAL4},
        {VGSK_D, SDL_SCANCODE_D},
        {VGSK_DECIMAL, SDL_SCANCODE_KP_PERIOD},
        {VGSK_DELETE, SDL_SCANCODE_DELETE},
        {VGSK_DIVIDE, SDL_SCANCODE_KP_DIVIDE},
        {VGSK_DOWN, SDL_SCANCODE_DOWN},
        {VGSK_E, SDL_SCANCODE_E},
        {VGSK_END, SDL_SCANCODE_END},
        {VGSK_EQUALS, SDL_SCANCODE_EQUALS},
        {VGSK_ESCAPE, SDL_SCANCODE_ESCAPE},
        {VGSK_F, SDL_SCANCODE_F},
        {VGSK_F1, SDL_SCANCODE_F1},
        {VGSK_F2, SDL_SCANCODE_F2},
        {VGSK_F3, SDL_SCANCODE_F3},
        {VGSK_F4, SDL_SCANCODE_F4},
        {VGSK_F5, SDL_SCANCODE_F5},
        {VGSK_F6, SDL_SCANCODE_F6},
        {VGSK_F7, SDL_SCANCODE_F7},
        {VGSK_F8, SDL_SCANCODE_F8},
        {VGSK_F9, SDL_SCANCODE_F9},
        {VGSK_F10, SDL_SCANCODE_F10},
        {VGSK_F11, SDL_SCANCODE_F11},
        {VGSK_F12, SDL_SCANCODE_F12},
        {VGSK_F13, SDL_SCANCODE_F13},
        {VGSK_F14, SDL_SCANCODE_F14},
        {VGSK_F15, SDL_SCANCODE_F15},
        {VGSK_G, SDL_SCANCODE_G},
        {VGSK_GRAVE, SDL_SCANCODE_GRAVE},
        {VGSK_H, SDL_SCANCODE_H},
        {VGSK_HOME, SDL_SCANCODE_HOME},
        {VGSK_I, SDL_SCANCODE_I},
        {VGSK_INSERT, SDL_SCANCODE_INSERT},
        {VGSK_J, SDL_SCANCODE_J},
        {VGSK_K, SDL_SCANCODE_K},
        {VGSK_KANA, SDL_SCANCODE_INTERNATIONAL2},
        {VGSK_KANJI, SDL_SCANCODE_LANG5},
        {VGSK_L, SDL_SCANCODE_L},
        {VGSK_LBRACKET, SDL_SCANCODE_LEFTBRACKET},
        {VGSK_LCONTROL, SDL_SCANCODE_LCTRL},
        {VGSK_LEFT, SDL_SCANCODE_LEFT},
        {VGSK_LMENU, SDL_SCANCODE_LALT},
        {VGSK_LSHIFT, SDL_SCANCODE_LSHIFT},
        {VGSK_LWIN, SDL_SCANCODE_LGUI},
        {VGSK_M, SDL_SCANCODE_M},
        {VGSK_MAIL, SDL_SCANCODE_MAIL},
        {VGSK_MEDIASELECT, SDL_SCANCODE_MEDIASELECT},
        {VGSK_MEDIASTOP, SDL_SCANCODE_AUDIOSTOP},
        {VGSK_MINUS, SDL_SCANCODE_MINUS},
        {VGSK_MULTIPLY, SDL_SCANCODE_KP_MULTIPLY},
        {VGSK_MUTE, SDL_SCANCODE_MUTE},
        {VGSK_MYCOMPUTER, SDL_SCANCODE_COMPUTER},
        {VGSK_N, SDL_SCANCODE_N},
        {VGSK_NEXT, SDL_SCANCODE_PAGEDOWN},
        {VGSK_NEXTTRACK, SDL_SCANCODE_AUDIONEXT},
        {VGSK_NOCONVERT, SDL_SCANCODE_INTERNATIONAL5},
        {VGSK_NUMLOCK, SDL_SCANCODE_NUMLOCKCLEAR},
        {VGSK_NUMPAD0, SDL_SCANCODE_KP_0},
        {VGSK_NUMPAD1, SDL_SCANCODE_KP_1},
        {VGSK_NUMPAD2, SDL_SCANCODE_KP_2},
        {VGSK_NUMPAD3, SDL_SCANCODE_KP_3},
        {VGSK_NUMPAD4, SDL_SCANCODE_KP_4},
        {VGSK_NUMPAD5, SDL_SCANCODE_KP_5},
        {VGSK_NUMPAD6, SDL_SCANCODE_KP_6},
        {VGSK_NUMPAD7, SDL_SCANCODE_KP_7},
        {VGSK_NUMPAD8, SDL_SCANCODE_KP_8},
        {VGSK_NUMPAD9, SDL_SCANCODE_KP_9},
        {VGSK_NUMPADCOMMA, SDL_SCANCODE_KP_COMMA},
        {VGSK_NUMPADENTER, SDL_SCANCODE_KP_ENTER},
        {VGSK_NUMPADEQUALS, SDL_SCANCODE_KP_EQUALS},
        {VGSK_O, SDL_SCANCODE_O},
        {VGSK_OEM_102, SDL_SCANCODE_NONUSBACKSLASH},
        {VGSK_P, SDL_SCANCODE_P},
        {VGSK_PAUSE, SDL_SCANCODE_PAUSE},
        {VGSK_PERIOD, SDL_SCANCODE_PERIOD},
        {VGSK_PLAYPAUSE, SDL_SCANCODE_AUDIOPLAY},
        {VGSK_POWER, SDL_SCANCODE_POWER},
        {VGSK_PREVTRACK, SDL_SCANCODE_AUDIOPREV},
        {VGSK_PRIOR, SDL_SCANCODE_PAGEUP},
        {VGSK_Q, SDL_SCANCODE_Q},
        {VGSK_R, SDL_SCANCODE_R},
        {VGSK_RBRACKET, SDL_SCANCODE_RIGHTBRACKET},
        {VGSK_RCONTROL, SDL_SCANCODE_RCTRL},
        {VGSK_RETURN, SDL_SCANCODE_RETURN},
        {VGSK_RIGHT, SDL_SCANCODE_RIGHT},
        {VGSK_RMENU, SDL_SCANCODE_RALT},
        {VGSK_RSHIFT, SDL_SCANCODE_RSHIFT},
        {VGSK_RWIN, SDL_SCANCODE_RGUI},
        {VGSK_S, SDL_SCANCODE_S},
        {VGSK_SCROLL, SDL_SCANCODE_SCROLLLOCK},
        {VGSK_SEMICOLON, SDL_SCANCODE_SEMICOLON},
        {VGSK_SLASH, SDL_SCANCODE_SLASH},
        {VGSK_SLEEP, SDL_SCANCODE_SLEEP},
        {VGSK_SPACE, SDL_SCANCODE_SPACE},
        {VGSK_STOP, SDL_SCANCODE_STOP},
        {VGSK_SUBTRACT, SDL_SCANCODE_KP_MINUS},
        {VGSK_SYSRQ, SDL_SCANCODE_PRINTSCREEN},
        {VGSK_T, SDL_SCANCODE_T},
        {VGSK_TAB, SDL_SCANCODE_TAB},
        {VGSK_U, SDL_SCANCODE_U},
        {VGSK_UNDERLINE, SDL_SCANCODE_INTERNATIONAL1},
        {VGSK_UP, SDL_SCANCODE_UP},
        {VGSK_V, SDL_SCANCODE_V},
        {VGSK_VOLUMEDOWN, SDL_SCANCODE_VOLUMEDOWN},
        {VGSK_VOLUMEUP, SDL_SCANCODE_VOLUMEUP},
        {VGSK_W, SDL_SCANCODE_W},
        {VGSK_WEBBACK, SDL_SCANCODE_AC_BACK},
        {VGSK_WEBFAVORITES, SDL_SCANCODE_AC_BOOKMARKS},
        {VGSK_WEBFORWARD, SDL_SCANCODE_AC_FORWARD},
        {VGSK_WEBHOME, SDL_SCANCODE_AC_HOME},
        {VGSK_WEBREFRESH, SDL_SCANCODE_AC_REFRESH},
        {VGSK_WEBSEARCH, SDL_SCANCODE_AC_SEARCH},
        {VGSK_WEBSTOP, SDL_SCANCODE_AC_STOP},
        {VGSK_X, SDL_SCANCODE_X},
        {VGSK_Y, SDL_SCANCODE_Y},
        {VGSK_YEN, SDL_SCANCODE_INTERNATIONAL3},
        {VGSK_Z, SDL_SCANCODE_Z},
    };
    const Uint8* held = SDL_GetKeyboardState(nullptr);
    for (const auto& entry : mapping) {
        vgsx.keyboard.state[entry.key] = held[entry.scan];
    }
    vgsx.keyboard.state[VGSK_AT] = held[SDL_GetScancodeFromKey(SDLK_AT)];
    vgsx.keyboard.state[VGSK_COLON] = held[SDL_GetScancodeFromKey(SDLK_COLON)];
}

static SDL_Texture* createDisplayTexture(SDL_Renderer* renderer, int width, int height)
{
    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                            SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!texture) {
        printf("SDL_CreateTexture failed: %s\n", SDL_GetError());
        return nullptr;
    }
    if (SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE)) {
        printf("SDL_SetTextureBlendMode failed: %s\n", SDL_GetError());
        SDL_DestroyTexture(texture);
        return nullptr;
    }
    return texture;
}

static int clampMouseScroll(int value)
{
    if (value < -256) {
        return -256;
    }
    if (255 < value) {
        return 255;
    }
    return value;
}

static bool writePng(const char* path, const uint32_t* display, int width, int height)
{
    std::vector<uint8_t> raw;
    raw.resize((size_t)width * height * 4);
    const uint32_t* src = display;
    uint8_t* dst = raw.data();
    for (size_t i = 0, count = (size_t)width * height; i < count; i++) {
        uint32_t pixel = src[i];
        dst[0] = (pixel >> 16) & 0xFF;
        dst[1] = (pixel >> 8) & 0xFF;
        dst[2] = pixel & 0xFF;
        dst[3] = 0xFF;
        dst += 4;
    }
    return 0 != stbi_write_png(path, width, height, 4, raw.data(), width * 4);
}

static void screenShot()
{
    const char* filename = "screen.png";
    if (writePng(filename, vgsx.getDisplay(), vgsx.getDisplayWidth(), vgsx.getDisplayHeight())) {
        puts("Capture screen.png");
    } else {
        puts("Failed to capture screen.png");
    }
}

static uint8_t* loadBinary(const char* path, int* size)
{
    try {
        std::ifstream ifs(path, std::ios::binary);
        ifs.seekg(0, std::ios::end);
        *size = (int)ifs.tellg();
        ifs.seekg(0);
        uint8_t* program = new uint8_t[*size];
        ifs.read((char*)program, *size);
        return program;
    } catch (...) {
        return nullptr;
    }
}

static void put_usage()
{
    puts("usage: vgsx [-i]");
    puts("            [-d]");
    puts("            [-m]");
    puts("            [-rsv]");
    puts("            [--ym-analog=off|clean|subtle|real|re1e|warm]");
    puts("            [-g /path/to/pattern.chr]");
    puts("            [-c /path/to/palette.bin]");
    puts("            [-b /path/to/bgm.vgm]");
    puts("            [-s /path/to/sfx.wav]");
    puts("            [--plugin path] (load a user I/O library)");
    puts("            [-x expected_exit_code]");
    puts("            [--profile] (print frame phase timings)");
    puts("            [--no-vsync] (disable display vertical sync)");
    puts("            { /path/to/program.elf | /path/to/program.rom }");
}

static void audioCallback(void* userdata, Uint8* stream, int len)
{
    memset(stream, 0, len);
    SoundLock lock(soundMutex);
    vgsx.tickSound((int16_t*)stream, len / 2);
}

static void applyMouseOption(bool enableMouse)
{
    if (enableMouse) {
        vgsx.mouseEnabled();
    } else {
        vgsx.mouseDisabled();
    }
}

static void updateMouse(SDL_Window* window, bool enableMouse)
{
    int x = -1;
    int y = -1;
    bool left = false;
    bool right = false;

    if (!window || SDL_GetKeyboardFocus() != window || SDL_GetMouseFocus() != window) {
        pendingMouseScrollV = 0;
        pendingMouseScrollH = 0;
    } else {
        int globalX = 0;
        int globalY = 0;
        int windowX = 0;
        int windowY = 0;
        int windowWidth = 0;
        int windowHeight = 0;
        Uint32 buttons = SDL_GetGlobalMouseState(&globalX, &globalY);
        SDL_GetWindowPosition(window, &windowX, &windowY);
        SDL_GetWindowSize(window, &windowWidth, &windowHeight);
#ifndef __APPLE__
        int topBorder = 0;
        int leftBorder = 0;
        int bottomBorder = 0;
        int rightBorder = 0;
        if (0 == SDL_GetWindowBordersSize(window, &topBorder, &leftBorder, &bottomBorder, &rightBorder)) {
            windowX += leftBorder;
            windowY += topBorder;
        }
#endif
        int localX = globalX - windowX;
        int localY = globalY - windowY;
        if (0 <= localX && localX < windowWidth && 0 <= localY && localY < windowHeight) {
            x = localX * VDP_WIDTH / windowWidth;
            y = localY * VDP_HEIGHT / windowHeight;
        }
        left = 0 != (buttons & SDL_BUTTON(SDL_BUTTON_LEFT));
        right = 0 != (buttons & SDL_BUTTON(SDL_BUTTON_RIGHT));
    }
    if (window && enableMouse && !(windowOptions & VGSX_SYSTEM_CURSOR)) {
        bool hide = 0 <= x && x < VDP_WIDTH && 0 <= y && y < VDP_HEIGHT;
#ifdef __APPLE__
        hide = hide && SDL_GetMouseFocus() == window && SDL_GetKeyboardFocus() == window;
#endif
        const int desired = hide ? SDL_DISABLE : SDL_ENABLE;
        if (SDL_ShowCursor(SDL_QUERY) != desired) {
            if (SDL_ShowCursor(desired) < 0) {
                SDL_Log("SDL_ShowCursor failed: %s", SDL_GetError());
            }
        }
#ifdef __APPLE__
        else if (hide) {
            // Cocoa can restore the arrow without changing SDL's visibility flag.
            SDL_SetCursor(nullptr);
        }
#endif
    }
    vgsx.mouseUpdate(x, y, left, right, pendingMouseScrollV, pendingMouseScrollH);
    pendingMouseScrollV = 0;
    pendingMouseScrollH = 0;
}

static void file_dump(const char* fname)
{
    FILE* fp = fopen(fname, "rb");
    if (fp) {
        printf("\n[%s]\n", fname);
        uint8_t buf[16];
        int n;
        int offset = 0;
        int totalSize = 0;
        while (0 < (n = fread(buf, 1, 16, fp))) {
            totalSize += n;
            printf("%06X", offset);
            char ascii[17];
            memset(ascii, 0, sizeof(ascii));
            int j;
            for (j = 0; j < n; j++) {
                if (8 == j) {
                    printf(" - %02X", buf[j]);
                } else {
                    printf(" %02X", buf[j]);
                }
                ascii[j] = isprint(buf[j]) ? buf[j] : '.';
            }
            for (; j < 16; j++) {
                if (8 == j) {
                    printf("     ");
                } else {
                    printf("   ");
                }
            }
            printf("  %s\n", ascii);
            offset += 0x10;
        }
        fclose(fp);
        printf("Size: %d bytes\n", totalSize);
    }
}

template <typename T>
static bool loadSymbol(void* library, const char* path, const char* name, T& function)
{
    function = reinterpret_cast<T>(SDL_LoadFunction(library, name));
    if (function) return true;
    fprintf(stderr, "Plugin '%s' missing %s: %s\n", path, name, SDL_GetError());
    return false;
}

static const VGSX_HostAPI hostApi = {
    VGSX_HOST_API_VERSION, sizeof(VGSX_HostAPI),
    [](const uint8_t* data, uint32_t size) -> int {
        SoundLock lock(soundMutex);
        return vgsx.playVgmFromMemory(data, size);
    },
    []() { SoundLock lock(soundMutex); vgsx.stopVgm(); },
    []() -> int { SoundLock lock(soundMutex); return vgsx.isVgmPlaying(); },
    []() { SoundLock lock(soundMutex); return vgsx.getVgmPositionSamples(); },
    vgsx.ctx.ram, sizeof(vgsx.ctx.ram),
    [](uint32_t flags) {
        windowOptions = flags;
        vgsx.setMouseCursorSuppressed((flags & VGSX_SYSTEM_CURSOR) != 0);
    },
    [](int dirty) { unsavedChanges = dirty != 0; },
    []() { quitRequested = true; },
};

static bool confirmQuit(SDL_Window* window)
{
    if (!window || !unsavedChanges) return true;
    enum { Cancel, Discard };
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, Cancel, "Cancel"},
        {0, Discard, "Quit Without Saving"},
    };
    const SDL_MessageBoxData dialog = {
        SDL_MESSAGEBOX_WARNING, window, SDL_GetWindowTitle(window),
        "Quit and discard unsaved changes?", 2, buttons, nullptr
    };
    int choice = Cancel;
    if (SDL_ShowMessageBox(&dialog, &choice) < 0) {
        SDL_Log("Quit confirmation failed: %s", SDL_GetError());
        return false;
    }
    return choice == Discard;
}

// Optional host-specific extension for plugins that request a screenshot.
static int (*takeScreenshotRequest)(void) = nullptr;

static bool loadPlugin(const char* path, decltype(&vgsx_plugin_frame)& frame,
                       decltype(&vgsx_plugin_init)& init)
{
    void* handle = SDL_LoadObject(path);
    if (!handle) {
        fprintf(stderr, "Cannot load plugin '%s': %s\n", path, SDL_GetError());
        return false;
    }
    std::shared_ptr<void> library(handle, SDL_UnloadObject);
    decltype(&vgsx_plugin_input) input;
    decltype(&vgsx_plugin_output) output;
    if (!loadSymbol(handle, path, "vgsx_plugin_frame", frame) ||
        !loadSymbol(handle, path, "vgsx_plugin_input", input) ||
        !loadSymbol(handle, path, "vgsx_plugin_output", output)) {
        return false;
    }

    takeScreenshotRequest = reinterpret_cast<decltype(takeScreenshotRequest)>(
        SDL_LoadFunction(handle, "vgsx_plugin_take_screenshot_request"));
    init = reinterpret_cast<decltype(&vgsx_plugin_init)>(SDL_LoadFunction(handle, "vgsx_plugin_init"));
    if (!init) SDL_ClearError();

    // The global core can still perform I/O in its destructor after main returns.
    vgsx.subscribeInput([library, input](uint32_t port) { return input(port); });
    vgsx.subscribeOutput([library, output](uint32_t port, uint32_t value) { output(port, value); });
    return true;
}

int main(int argc, char* argv[])
{
    crtFilter.init();
    vgsx.setLogCallback([](VGSX::LogLevel level, const char* msg) {
        std::string lv;
        switch (level) {
            case VGSX::LogLevel::I: lv = "info"; break;
            case VGSX::LogLevel::N: lv = "notice"; break;
            case VGSX::LogLevel::W: lv = "warning"; break;
            case VGSX::LogLevel::E: lv = "error"; break;
            default: lv = "unknown"; break;
        }
        printf("[%s] %s\n", lv.c_str(), msg);
    });
    const char* pluginPath = nullptr;
    const char* programPath = nullptr;
    uint16_t pindex = 0;
    uint16_t bindex = 0;
    uint8_t sindex = 0;
    bool consoleMode = false;
    int32_t expectedExitCode = 0;
    bool isFirstOption = true;
    bool print_dump = false;
    bool enableMouse = false;
    YmAnalogOption ymAnalogOption = YmAnalogOption::Real;
    bool profileFrames = false;
    bool enableVsync = true;
    vgsx.disableBootBios();
    for (int i = 1; i < argc; i++) {
        if ('-' == argv[i][0]) {
            if (0 == strcmp(argv[i], "--plugin")) {
                if (pluginPath || i + 1 >= argc || !argv[i + 1][0] || argv[i + 1][0] == '-') {
                    fprintf(stderr, "--plugin requires a single library path and may only be specified once.\n");
                    return 1;
                }
                pluginPath = argv[++i];
                isFirstOption = false;
                continue;
            }
            if (0 == strcmp(argv[i], "--no-vsync")) {
                enableVsync = false;
                isFirstOption = false;
                continue;
            }
            if (0 == strcmp(argv[i], "--profile")) {
                profileFrames = true;
                isFirstOption = false;
                continue;
            }
            if (0 == strncmp(argv[i], "--ym-analog=", 12)) {
                const char* value = argv[i] + 12;
                if (0 == strcmp(value, "off")) {
                    ymAnalogOption = YmAnalogOption::Off;
                } else if (0 == strcmp(value, "clean")) {
                    ymAnalogOption = YmAnalogOption::Clean;
                } else if (0 == strcmp(value, "subtle")) {
                    ymAnalogOption = YmAnalogOption::Subtle;
                } else if (0 == strcmp(value, "real")) {
                    ymAnalogOption = YmAnalogOption::Real;
                } else if (0 == strcmp(value, "re1e")) {
                    ymAnalogOption = YmAnalogOption::Re1e;
                } else if (0 == strcmp(value, "warm")) {
                    ymAnalogOption = YmAnalogOption::Warm;
                } else {
                    put_usage();
                    return 1;
                }
                isFirstOption = false;
                continue;
            }
            switch (tolower(argv[i][1])) {
                case 'x': {
                    if (argc <= i + 1) {
                        put_usage();
                        return 1;
                    }
                    i++;
                    expectedExitCode = atoi(argv[i]);
                    consoleMode = true;
                    break;
                }
                case 'g': {
                    if (argc <= i + 1) {
                        put_usage();
                        return 1;
                    }
                    i++;
                    int size;
                    void* data;
                    data = loadBinary(argv[i], &size);
                    if (!vgsx.loadPattern(pindex, data, size)) {
                        exit(255);
                    } else {
                        if (32 < size) {
                            printf("Loaded character patterns: %d to %d (%s)\n", pindex, pindex + size / 32 - 1, argv[i]);
                        } else {
                            printf("Loaded character pattern: %d\n", pindex);
                        }
                    }
                    free(data);
                    pindex += size / 32;
                    break;
                }
                case 'c': {
                    if (argc <= i + 1) {
                        put_usage();
                        return 1;
                    }
                    i++;
                    int size;
                    void* data;
                    data = loadBinary(argv[i], &size);
                    if (!vgsx.loadPalette(data, size)) {
                        exit(255);
                    } else {
                        printf("Loaded default palette: %s\n", argv[i]);
                    }
                    free(data);
                    break;
                }
                case 'b': {
                    if (argc <= i + 1) {
                        put_usage();
                        return 1;
                    }
                    i++;
                    int size;
                    void* data;
                    data = loadBinary(argv[i], &size);
                    if (!vgsx.loadVgm(bindex, data, size)) {
                        puts(vgsx.getLastError());
                        exit(255);
                    } else {
                        printf("Loaded VGM #%d: %s (%d bytes)\n", bindex, argv[i], size);
                        bindex++;
                    }
                    break;
                }
                case 's': {
                    if (argc <= i + 1) {
                        put_usage();
                        return 1;
                    }
                    i++;
                    int size;
                    void* data;
                    data = loadBinary(argv[i], &size);
                    printf("Loading SFX #%d: %s (%d bytes)\n", sindex, argv[i], size);
                    if (!vgsx.loadWav(sindex, data, size)) {
                        puts(vgsx.getLastError());
                        exit(255);
                    } else {
                        sindex++;
                    }
                    break;
                }
                case 'i':
                    if (!isFirstOption) {
                        puts("The `-i` option must be specified first.");
                        put_usage();
                        return 1;
                    }
                    vgsx.enableBootBios();
                    break;
                case 'd':
                    print_dump = true;
                    break;
                case 'm':
                    enableMouse = true;
                    break;
                case 'r':
                    if (0 == strcasecmp(argv[i], "-rsv")) {
                        vgsx.mouseScrollReverseV(true);
                    }
                    break;
                default:
                    put_usage();
                    return 1;
            }
        } else {
            if (programPath) {
                put_usage();
                return 1;
            }
            programPath = argv[i];
        }
        isFirstOption = false;
    }

    if (!programPath) {
        put_usage();
        return 1;
    }

    decltype(&vgsx_plugin_frame) pluginFrame = nullptr;
    decltype(&vgsx_plugin_init) pluginInit = nullptr;
    if (pluginPath && !loadPlugin(pluginPath, pluginFrame, pluginInit)) return 1;

    uint8_t* program;
    int programSize;
    program = loadBinary(programPath, &programSize);
    if (0 == memcmp(program, "VGSX", 4)) {
        if (!vgsx.loadRom(program, programSize)) {
            printf("Load failed: %s\n", vgsx.getLastError());
            exit(255);
        }
    } else {
        if (!vgsx.loadProgram(program, programSize)) {
            printf("Load failed: %s\n", vgsx.getLastError());
            exit(255);
        }
    }
    puts("Load succeed.");

    switch (ymAnalogOption) {
        case YmAnalogOption::Off:
            vgsx.setYm2612AnalogEnabled(false);
            break;
        case YmAnalogOption::Clean:
            vgsx.useYm2612AnalogCleanPreset();
            break;
        case YmAnalogOption::Subtle:
            vgsx.useYm2612AnalogSubtlePreset();
            break;
        case YmAnalogOption::Real:
            vgsx.useYm2612AnalogRealPreset();
            break;
        case YmAnalogOption::Re1e:
            vgsx.useYm2612AnalogRe1ePreset();
            break;
        case YmAnalogOption::Warm:
            vgsx.useYm2612AnalogWarmPreset();
            break;
    }

    SDL_AudioDeviceID audioDeviceId = 0;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* displayTexture = nullptr;
    SDL_Texture* crtTexture = nullptr;
    std::vector<uint32_t> scaledDisplay;

    if (!consoleMode) {
        SDL_version sdlVersion;
        SDL_GetVersion(&sdlVersion);
        printf("SDL version: %d.%d.%d\n", sdlVersion.major, sdlVersion.minor, sdlVersion.patch);
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS)) {
            printf("SDL_Init failed: %s\n", SDL_GetError());
            exit(-1);
        }

        puts("Initializing AudioDriver");
        SDL_AudioSpec desired;
        SDL_AudioSpec obtained;
        desired.freq = 44100;
        desired.format = AUDIO_S16LSB;
        desired.channels = 2;
        desired.samples = 2048;
        desired.callback = audioCallback;
        desired.userdata = &vgsx;
        audioDeviceId = SDL_OpenAudioDevice(nullptr, 0, &desired, &obtained, 0);
        if (0 == audioDeviceId) {
            printf(" ... SDL_OpenAudioDevice failed: %s\n", SDL_GetError());
            exit(-1);
        }
        printf("- obtained.freq = %d\n", obtained.freq);
        printf("- obtained.format = %X\n", obtained.format);
        printf("- obtained.channels = %d\n", obtained.channels);
        printf("- obtained.samples = %d\n", obtained.samples);

        window = SDL_CreateWindow(
            "VGS-X for SDL2",
            SDL_WINDOWPOS_UNDEFINED,
            SDL_WINDOWPOS_UNDEFINED,
            vgsx.getDisplayWidth(),
            vgsx.getDisplayHeight(),
            0);
        if (!window) {
            printf("SDL_CreateWindow failed: %s\n", SDL_GetError());
            exit(-1);
        }
        // The emulator uses key events only. Disable macOS accent suggestions on held keys.
        SDL_StopTextInput();

        // Preserve synchronized presentation by default. The frame pacer
        // counts this wait toward the same 60 Hz deadline.
        const Uint32 rendererFlags = SDL_RENDERER_ACCELERATED |
            (enableVsync ? SDL_RENDERER_PRESENTVSYNC : 0);
        renderer = SDL_CreateRenderer(window, -1, rendererFlags);
        if (!renderer) {
            printf("SDL_CreateRenderer failed: %s\n", SDL_GetError());
            exit(-1);
        }
        if (profileFrames) {
            SDL_RendererInfo info;
            if (0 == SDL_GetRendererInfo(renderer, &info)) {
                printf("Frame profile renderer: %s vsync=%s\n", info.name,
                       info.flags & SDL_RENDERER_PRESENTVSYNC ? "on" : "off");
            } else {
                printf("SDL_GetRendererInfo failed: %s\n", SDL_GetError());
            }
        }
        displayTexture = createDisplayTexture(renderer, vgsx.getDisplayWidth(), vgsx.getDisplayHeight());
        if (!displayTexture) exit(-1);
    }

    printf("Start main loop.\n");
    SDL_Event event;
    unsigned int loopCount = 0;
    unsigned int lastProfileFrame = 0;
    bool quit = false;
    bool renderFailed = false;
    bool stabled = true;
    bool swPressed[10];
    double totalClocks = 0.0;
    uint32_t maxClocks = 0;
    memset(swPressed, 0, sizeof(swPressed));
    vgsx.reset();
    if (pluginInit) pluginInit(&hostApi);
    if (!consoleMode) {
        SDL_PauseAudioDevice(audioDeviceId, 0);
    }
    applyMouseOption(enableMouse);
    using FramePacer = frame_timing::FramePacer;
    using FrameClock = FramePacer::Clock;
    FramePacer framePacer(FrameClock::now());
    std::vector<uint32_t> previousFrame;
    int previousWidth = 0;
    auto needsPresent = [&]() {
        if (!(windowOptions & VGSX_SKIP_UNCHANGED_FRAMES)) return true;
        if (enableCrtFilter) {
            previousFrame.clear();
            return true;
        }
        const int width = vgsx.getDisplayWidth();
        const size_t count = (size_t)width * vgsx.getDisplayHeight();
        const auto* pixels = vgsx.getDisplay();
        if (previousWidth == width && previousFrame.size() == count &&
            !memcmp(previousFrame.data(), pixels, count * sizeof(*pixels))) return false;
        previousWidth = width;
        previousFrame.assign(pixels, pixels + count);
        return true;
    };
    MidiHost midiHost(vgsx.midi);
    while (!quit && !vgsx.isExit()) {
        midiHost.poll();
        loopCount++;
        const auto start = FrameClock::now();
        auto eventsEnd = start, audioLockEnd = start, inputEnd = start, tickEnd = start;
        auto scaleEnd = start, uploadEnd = start, presentEnd = start;
        auto checkpoint = [&]() { return profileFrames ? FrameClock::now() : start; };
        memset(vgsx.key.sw_push, 0, sizeof(vgsx.key.sw_push));
        while (!consoleMode && SDL_PollEvent(&event)) {
            if (event.type == SDL_WINDOWEVENT || event.type == SDL_RENDER_TARGETS_RESET ||
                event.type == SDL_RENDER_DEVICE_RESET) {
                previousFrame.clear();
            }
            const bool shortcut = (windowOptions & VGSX_QUIT_SHORTCUT) &&
                event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_q &&
                (event.key.keysym.mod & (KMOD_CTRL | KMOD_GUI));
            if (event.type == SDL_QUIT || shortcut) {
                quit = true;
            } else if (event.type == SDL_MOUSEWHEEL) {
                int scrollX = event.wheel.x;
                int scrollY = event.wheel.y;
                if (SDL_MOUSEWHEEL_FLIPPED == event.wheel.direction) {
                    scrollX = -scrollX;
                    scrollY = -scrollY;
                }
                pendingMouseScrollH = clampMouseScroll(pendingMouseScrollH + scrollX);
                pendingMouseScrollV = clampMouseScroll(pendingMouseScrollV + scrollY);
            } else if (event.type == SDL_KEYDOWN) {
                const int switchIndex = getSwitchIndexFromKeycode(event.key.keysym.sym);
                if (0 <= switchIndex) {
                    if (!vgsx.keyboard.enabled && !swPressed[switchIndex]) {
                        vgsx.key.sw_push[switchIndex] = 1;
                        swPressed[switchIndex] = true;
                    }
                    continue;
                }
                switch (event.key.keysym.sym) {
                    case SDLK_UP: vgsx.keyboardPad.up = 1; break;
                    case SDLK_DOWN: vgsx.keyboardPad.down = 1; break;
                    case SDLK_LEFT: vgsx.keyboardPad.left = 1; break;
                    case SDLK_RIGHT: vgsx.keyboardPad.right = 1; break;
                    case SDLK_z: vgsx.keyboardPad.a = 1; break;
                    case SDLK_x: vgsx.keyboardPad.b = 1; break;
                    case SDLK_a: vgsx.keyboardPad.x = 1; break;
                    case SDLK_s: vgsx.keyboardPad.y = 1; break;
                    case SDLK_SPACE: vgsx.keyboardPad.start = 1; break;
                    default: break;
                }
                if (vgsx.keyboard.enabled) continue;
                switch (event.key.keysym.sym) {
                    case SDLK_f:
                        enableCrtFilter = !enableCrtFilter;
                        printf("CRT filter: %s\n", enableCrtFilter ? "ON" : "OFF");
                        break;
                    case SDLK_q: quit = true; break;
                    case SDLK_r: { SoundLock lock(soundMutex); vgsx.reset(); break; }
                    case SDLK_c: screenShot(); break;
                }
            } else if (event.type == SDL_KEYUP) {
                const int switchIndex = getSwitchIndexFromKeycode(event.key.keysym.sym);
                if (0 <= switchIndex) {
                    swPressed[switchIndex] = false;
                    continue;
                }
                switch (event.key.keysym.sym) {
                    case SDLK_UP: vgsx.keyboardPad.up = 0; break;
                    case SDLK_DOWN: vgsx.keyboardPad.down = 0; break;
                    case SDLK_LEFT: vgsx.keyboardPad.left = 0; break;
                    case SDLK_RIGHT: vgsx.keyboardPad.right = 0; break;
                    case SDLK_z: vgsx.keyboardPad.a = 0; break;
                    case SDLK_x: vgsx.keyboardPad.b = 0; break;
                    case SDLK_a: vgsx.keyboardPad.x = 0; break;
                    case SDLK_s: vgsx.keyboardPad.y = 0; break;
                    case SDLK_SPACE: vgsx.keyboardPad.start = 0; break;
                }
            }
        }
        // Coalesce a shortcut and SDL_QUIT from the same event batch.
        if (quit || quitRequested) {
            quitRequested = false;
            quit = confirmQuit(window);
        }
        if (!quit) {
            eventsEnd = checkpoint();
            std::unique_lock<std::recursive_mutex> lock(soundMutex);
            audioLockEnd = checkpoint();
            if (!consoleMode) updateKeyboard();
            updateMouse(window, enableMouse);
            inputEnd = checkpoint();
            vgsx.tick();
            lock.unlock();
            if (takeScreenshotRequest && takeScreenshotRequest()) screenShot();
            if (pluginFrame) pluginFrame();
            tickEnd = checkpoint();
            totalClocks += vgsx.ctx.frameClocks;
            if (maxClocks < vgsx.ctx.frameClocks) {
                maxClocks = vgsx.ctx.frameClocks;
                printf("Update the peak CPU clock rate: %dHz per frame.\n", maxClocks);
            }
            const bool present = !consoleMode && needsPresent();
            if (!present) scaleEnd = uploadEnd = presentEnd = checkpoint();
            if (present) {
                const int displayWidth = vgsx.getDisplayWidth();
                const int displayHeight = vgsx.getDisplayHeight();
                const uint32_t* display = vgsx.getDisplay();
                uint32_t* texturePixels = nullptr;
                int texturePitchBytes = 0;
                // Only the CRT filter needs the expanded image. Uploading an
                // unfiltered 2x copy costs four times the texture data without
                // changing the picture in the display-sized window.
                if (enableCrtFilter) {
                    if (!crtTexture) {
                        crtTexture = createDisplayTexture(renderer, displayWidth * kDisplayScale2x,
                                                           displayHeight * kDisplayScale2x);
                        if (!crtTexture) {
                            renderFailed = true;
                            quit = true;
                            continue;
                        }
                        scaledDisplay.resize((size_t)displayWidth * kDisplayScale2x * displayHeight * kDisplayScale2x);
                    }
                    crtFilter.apply2x(display, scaledDisplay.data(), displayWidth, displayHeight);
                }
                SDL_Texture* activeTexture = enableCrtFilter ? crtTexture : displayTexture;
                scaleEnd = checkpoint();
                uploadEnd = presentEnd = scaleEnd;
                if (SDL_LockTexture(activeTexture, nullptr, (void**)&texturePixels, &texturePitchBytes)) {
                    printf("SDL_LockTexture failed: %s\n", SDL_GetError());
                    renderFailed = true;
                    quit = true;
                } else {
                    const int textureWidth = displayWidth * (enableCrtFilter ? kDisplayScale2x : 1);
                    const int textureHeight = displayHeight * (enableCrtFilter ? kDisplayScale2x : 1);
                    const int texturePitchPixels = texturePitchBytes / (int)sizeof(uint32_t);
                    if (enableCrtFilter) {
                        for (int y = 0; y < textureHeight; y++) {
                            memcpy(&texturePixels[y * texturePitchPixels], &scaledDisplay[(size_t)y * textureWidth], (size_t)textureWidth * sizeof(uint32_t));
                        }
                    } else {
                        display_upload::copyOpaque(display, texturePixels, displayWidth, displayHeight, texturePitchPixels);
                    }
                    SDL_UnlockTexture(activeTexture);
                    if (SDL_RenderClear(renderer) || SDL_RenderCopy(renderer, activeTexture, nullptr, nullptr)) {
                        printf("SDL rendering failed: %s\n", SDL_GetError());
                        renderFailed = true;
                        quit = true;
                        continue;
                    }
                    uploadEnd = checkpoint();
                    SDL_RenderPresent(renderer);
                    presentEnd = checkpoint();
                }
            }
            const auto finished = FrameClock::now();
            const auto elapsed = finished - start;
            const bool late = FramePacer::isLate(elapsed);
            auto micros = [](auto duration) {
                return (long long)std::chrono::duration_cast<std::chrono::microseconds>(duration).count();
            };
            if (profileFrames && (loopCount == 1 || loopCount % 120 == 0 ||
                                  (late && loopCount - lastProfileFrame >= 30))) {
                lastProfileFrame = loopCount;
                printf("Frame profile: frame=%u crt=%s events=%lldus audio_wait=%lldus input=%lldus cpu_vdp=%lldus "
                       "scale=%lldus upload=%lldus present=%lldus total=%lldus\n",
                       loopCount, enableCrtFilter ? "on" : "off", micros(eventsEnd - start), micros(audioLockEnd - eventsEnd),
                       micros(inputEnd - audioLockEnd), micros(tickEnd - inputEnd), micros(scaleEnd - tickEnd),
                       micros(uploadEnd - scaleEnd), micros(presentEnd - uploadEnd), micros(elapsed));
            }
            if (late && stabled) {
                stabled = false;
                printf("warning: Frame rate is lagging (%lldus per frame)\n", micros(elapsed));
            } else if (!late && !stabled) {
                stabled = true;
                printf("Frame rate stabilized at 60 fps (%lldus per frame)\n", micros(elapsed));
            }
            std::this_thread::sleep_until(framePacer.nextFrame(finished));
        }
    }

    vgsx.saveImplicit();

    if (print_dump) {
        printf("\n[RAM DUMP]\n");
        uint8_t prevbin[16];
        uint32_t ramUsage = 0;
        for (int i = 0; i < sizeof(vgsx.ctx.ram); i += 16) {
            if (i != 0) {
                if (0 == memcmp(prevbin, &vgsx.ctx.ram[i], 16)) {
                    continue; // skip same data
                }
            }
            memcpy(prevbin, &vgsx.ctx.ram[i], 16);
            printf("%06X", 0xF00000 + i);
            for (int j = 0; j < 16; j++) {
                if (8 == j) {
                    printf(" - %02X", prevbin[j]);
                } else {
                    printf(" %02X", prevbin[j]);
                }
            }
            printf("  ");
            for (int j = 0; j < 16; j++) {
                if (isprint(prevbin[j])) {
                    putc(prevbin[j], stdout);
                } else {
                    putc('.', stdout);
                }
            }
            printf("\n");
            ramUsage += 16;
        }

        file_dump("save.dat");
        for (int i = 0; i < 256; i++) {
            char fname[80];
            snprintf(fname, sizeof(fname), "save%03d.dat", i);
            file_dump(fname);
        }
        printf("RAM usage: %d/%d (%d%%)\n", ramUsage, 1024 * 1024, ramUsage * 100 / 1024 / 1024);
    }

    if (0 < loopCount) {
        totalClocks /= loopCount;
        totalClocks *= 1000.0 / 60.0;
        if (totalClocks < 1000) {
            printf("\nAverage MC68030 Clocks: %.1fHz per second.\n", totalClocks);
        } else if (totalClocks < 1000000) {
            printf("\nAverage MC68030 Clocks: %.1fkHz per second.\n", totalClocks / 1000);
        } else {
            printf("\nAverage MC68030 Clocks: %.1fMHz per second.\n", totalClocks / 1000000);
        }
    }
    double max = maxClocks;
    max *= 1000.0 / 60.0;
    if (max < 1000) {
        printf("Maximum MC68030 Clocks: %.1fHz per second.\n", max);
    } else if (max < 1000000) {
        printf("Maximum MC68030 Clocks: %.1fkHz per second.\n", max / 1000);
    } else {
        printf("Maximum MC68030 Clocks: %.1fMHz per second.\n", max / 1000000);
    }
    if (crtTexture) {
        SDL_DestroyTexture(crtTexture);
    }
    if (displayTexture) {
        SDL_DestroyTexture(displayTexture);
    }
    if (renderer) {
        SDL_DestroyRenderer(renderer);
    }
    if (!(windowOptions & VGSX_SYSTEM_CURSOR) && window && enableMouse && SDL_ShowCursor(SDL_ENABLE) < 0) {
        SDL_Log("Failed to restore cursor: %s", SDL_GetError());
    }
    SDL_Quit();
    if (renderFailed) return 1;

    if (vgsx.isExit()) {
        auto exitCode = vgsx.getExitCode();
        printf("Detect exit: code=%d (0x%08X)\n", exitCode, exitCode);
        if (consoleMode) {
            if (expectedExitCode == exitCode) {
                puts("Excpected!");
                return 0;
            } else {
                puts("Unexpected!");
                return -1;
            }
        } else {
            return exitCode;
        }
    }
    return 0;
}
