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

VGSX_PLUGIN_API void vgsx_plugin_frame(void);
VGSX_PLUGIN_API uint32_t vgsx_plugin_input(uint32_t port);
VGSX_PLUGIN_API void vgsx_plugin_output(uint32_t port, uint32_t value);

#ifdef __cplusplus
}
#endif

#endif
