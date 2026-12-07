#include "../sdl2/vgsx_plugin.h"
#include <stdlib.h>

#ifdef VGSX_PLUGIN_WITH_INIT
static const VGSX_HostAPI* host;

void vgsx_plugin_init(const VGSX_HostAPI* api)
{
    if (api && api->version >= 1 && api->size >= sizeof(*api)) host = api;
}
#endif

uint32_t vgsx_plugin_input(uint32_t port) { return 0; }
void vgsx_plugin_output(uint32_t port, uint32_t value) {}

void vgsx_plugin_frame(void)
{
#ifdef VGSX_PLUGIN_WITH_INIT
    uint8_t song[258] = {
        'V', 'g', 'm', ' ', 254, [8] = 0x61, 1,
        [0x2c] = 0xb6, 0x0a, 0x75, [0x34] = 0xcc, [256] = 0x62, 0x66
    };
    if (!host || !host->vgm_play_memory(song, sizeof(song)) ||
        !host->vgm_is_playing() || host->vgm_position_samples()) exit(2);
    host->vgm_stop();
    if (host->vgm_is_playing()) exit(3);
#endif
    exit(0);
}
