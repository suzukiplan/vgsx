#include "../sdl2/vgsx_plugin.h"
#include <stdlib.h>

#ifdef VGSX_PLUGIN_WITH_INIT
static const VGSX_HostAPI* host;

void vgsx_plugin_init(const VGSX_HostAPI* api)
{
    if (!api || api->version < 2 || api->size < VGSX_HOST_API_V2_SIZE ||
        !api->ram || api->ram_size != 0x100000) exit(4);
    host = api;
    host->set_window_options(VGSX_SYSTEM_CURSOR | VGSX_SKIP_UNCHANGED_FRAMES | VGSX_QUIT_SHORTCUT);
    host->set_unsaved_changes(1);
}
#endif

uint32_t vgsx_plugin_input(uint32_t port) { return 0; }
void vgsx_plugin_output(uint32_t port, uint32_t value) {}

void vgsx_plugin_frame(void)
{
#ifdef VGSX_PLUGIN_WITH_INIT
    static int frames;
    if (++frames > 1) exit(5);
    uint8_t song[258] = {
        'V', 'g', 'm', ' ', 254, [8] = 0x61, 1,
        [0x2c] = 0xb6, 0x0a, 0x75, [0x34] = 0xcc, [256] = 0x62, 0x66
    };
    if (!host || !host->vgm_play_memory(song, sizeof(song)) ||
        !host->vgm_is_playing() || host->vgm_position_samples()) exit(2);
    host->vgm_stop();
    if (host->vgm_is_playing()) exit(3);
    host->set_unsaved_changes(0);
    host->request_quit();
#else
    exit(0);
#endif
}
