#ifndef VGSX_PLUGIN_H
#define VGSX_PLUGIN_H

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

#define VGSX_HOST_API_VERSION 1u

typedef struct VGSX_HostAPI {
    uint32_t version;
    uint32_t size;
    int (*vgm_play_memory)(const uint8_t* data, uint32_t size);
    void (*vgm_stop)(void);
    int (*vgm_is_playing)(void);
    uint32_t (*vgm_position_samples)(void);
} VGSX_HostAPI;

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
