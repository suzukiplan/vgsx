#include <vgs.h>
#include "tone.h"

enum { NOTE_COUNT = 12, VOICES = 6, WHITE_WIDTH = 40, LEFT = 20, TOP = 58 };

// C4 to B4, block 4, 7,670,454 Hz. Position is measured in half-white-key widths.
static const struct {
    uint8_t key;
    uint8_t position;
    uint16_t fnum;
    const char* label;
} notes[NOTE_COUNT] = {
    {VGSK_Z, 0, 644, "Z"},  {VGSK_S, 1, 682, "S"},  {VGSK_X, 2, 723, "X"},
    {VGSK_D, 3, 766, "D"},  {VGSK_C, 4, 811, "C"},  {VGSK_V, 6, 859, "V"},
    {VGSK_G, 7, 910, "G"},  {VGSK_B, 8, 965, "B"},  {VGSK_H, 9, 1022, "H"},
    {VGSK_N, 10, 1083, "N"}, {VGSK_J, 11, 1147, "J"}, {VGSK_M, 12, 1215, "M"},
};

static void fmWrite(int port, int reg, int value)
{
    VGS_OUT_YM2612_WRITE = (port << 16) | (reg << 8) | value;
}

static void playKeys(uint16_t pressed)
{
    // Zero is a free voice. Let the chip observe key-off before reusing a voice.
    static uint16_t voice[VOICES];
    uint16_t playing = 0;
    unsigned released = 0;
    for (int ch = 0; ch < VOICES; ch++) {
        if (voice[ch] && !(pressed & voice[ch])) {
            fmWrite(0, 0x28, ch + (ch >= 3));
            voice[ch] = 0;
            released |= 1u << ch;
        }
        playing |= voice[ch];
    }
    for (int i = 0; i < NOTE_COUNT; i++) {
        uint16_t bit = 1 << i;
        if (!(pressed & bit) || (playing & bit)) continue;
        int ch = 0;
        while (ch < VOICES && (voice[ch] || (released & (1u << ch)))) ch++;
        if (ch == VOICES) break;
        voice[ch] = bit;
        int port = ch / 3;
        int offset = ch % 3;
        fmWrite(port, 0xa4 + offset, (4 << 3) | (notes[i].fnum >> 8));
        fmWrite(port, 0xa0 + offset, notes[i].fnum & 0xff);
        fmWrite(0, 0x28, 0xf0 | (ch + (ch >= 3)));
    }
}

static uint16_t readMidiKeys(void)
{
    enum { FIRST_NOTE = 60, CHANNELS = 16 };
    static uint16_t held[CHANNELS];
    uint16_t started[CHANNELS] = {0};
    uint16_t pressed = 0;

    if (!vgs_midi_check()) {
        for (int ch = 0; ch < CHANNELS; ch++) held[ch] = 0;
        return 0;
    }
    uint32_t event;
    while ((event = vgs_midi_read()) != 0) {
        unsigned type = (event >> 28) & 7;
        unsigned ch = (event >> 24) & 15;
        unsigned data = event & 0xff;
        unsigned control = (event >> 8) & 0xff;
        if (type == 2 && (control == 120 || control == 123)) {
            held[ch] = started[ch] = 0;
        } else if (type <= 1 && data >= FIRST_NOTE && data < FIRST_NOTE + NOTE_COUNT) {
            uint16_t bit = 1u << (data - FIRST_NOTE);
            if (type == 1) {
                held[ch] |= bit;
                // Keep short taps audible when both events arrive in the same frame.
                started[ch] |= bit;
            } else {
                held[ch] &= ~bit;
            }
        }
    }
    for (int ch = 0; ch < CHANNELS; ch++) pressed |= held[ch] | started[ch];
    return pressed;
}

static void drawKeys(uint16_t pressed)
{
    // Black keys overlap the white keys at their upper ends.
    for (int black = 0; black <= 1; black++) {
        for (int i = 0; i < NOTE_COUNT; i++) {
            if ((notes[i].position & 1) != black) continue;
            int center = LEFT + (notes[i].position + 1) * WHITE_WIDTH / 2;
            int width = black ? 22 : WHITE_WIDTH - 2;
            uint32_t color = pressed & (1 << i) ? 0xff0000 : (black ? 0x121820 : 0xf5f5f5);
            vgs_draw_boxf(0, center - width / 2, TOP, width, black ? 51 : 90, color);
            vgs_pfont_print(0, center - vgs_pfont_strlen(notes[i].label) / 2,
                            black ? TOP - 12 : TOP + 96, 0, 0, notes[i].label);
        }
    }
}

int main(int argc, char* argv[])
{
    uint8_t keyboard[256];
    uint16_t previous = 0;
    vgs_keyboard_enabled(ON);
    vgs_draw_mode(0, ON);
    vgs_pfont_init(0);
    vgs_pfont_print(0, LEFT, 18, 0, 0, "APiano   C4 - B4");
    vgs_pfont_print(0, LEFT, 34, 0, 0, "PC keyboard / MIDI notes 60-71");
    drawKeys(0);
    for (int ch = 0; ch < VOICES; ch++) {
        for (unsigned i = 0; i < sizeof(tone) / sizeof(tone[0]); i++) {
            fmWrite(ch / 3, tone[i][0] + ch % 3, tone[i][1]);
        }
    }
    while (ON) {
        uint16_t pressed = readMidiKeys();
        if (vgs_keyboard_read((uint32_t)keyboard) == 0) {
            for (int i = 0; i < NOTE_COUNT; i++) {
                if (keyboard[notes[i].key]) pressed |= 1 << i;
            }
        }
        playKeys(pressed);
        if (pressed != previous) {
            drawKeys(pressed);
            previous = pressed;
        }
        vgs_vsync();
    }
}
