#ifndef VGSX_PLUGIN_H
#define VGSX_PLUGIN_H

#include <stddef.h>
#include <stdint.h>

#if defined(VGSX_PLUGIN_HOST)
#define VGSX_PLUGIN_API
#elif defined(_WIN32)
#define VGSX_PLUGIN_API __declspec(dllexport)
#else
#define VGSX_PLUGIN_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define VGSX_HOST_API_VERSION 2u

#define VGSX_SYSTEM_CURSOR 1u
#define VGSX_SKIP_UNCHANGED_FRAMES 2u
#define VGSX_QUIT_SHORTCUT 4u

typedef struct VGSX_HostAPI {
    uint32_t version;
    uint32_t size;
    int (*vgm_play_memory)(const uint8_t* data, uint32_t size);
    void (*vgm_stop)(void);
    int (*vgm_is_playing)(void);
    uint32_t (*vgm_position_samples)(void);

    // v2: main thread only. RAM is borrowed, starting at guest address 0xF00000.
    uint8_t* ram;
    uint32_t ram_size;
    void (*set_window_options)(uint32_t flags); // Call during init.
    void (*set_unsaved_changes)(int dirty);
    void (*request_quit)(void);
} VGSX_HostAPI;

#define VGSX_HOST_API_V1_SIZE offsetof(VGSX_HostAPI, ram)
#define VGSX_HOST_API_V2_SIZE (offsetof(VGSX_HostAPI, request_quit) + sizeof(void (*)(void)))

// Opt in so Windows does not require legacy plugins to export this symbol.
#if defined(VGSX_PLUGIN_HOST) || defined(VGSX_PLUGIN_WITH_INIT)
VGSX_PLUGIN_API void vgsx_plugin_init(const VGSX_HostAPI* api);
#endif

VGSX_PLUGIN_API void vgsx_plugin_frame(void);
VGSX_PLUGIN_API uint32_t vgsx_plugin_input(uint32_t port);
VGSX_PLUGIN_API void vgsx_plugin_output(uint32_t port, uint32_t value);

#ifdef __cplusplus
}
#endif

#endif
