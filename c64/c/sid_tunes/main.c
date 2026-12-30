/* sid_tunes — a tune on the C64's SID, or on a C64 Ultimate's SIDs
 *
 * A six-voice tune (music.txt, made into music.c by tune45 convert) played
 * by the library's tune player (<audio_tune.h>), tune_update once a frame
 * from the main loop (the raster's line 251 polled: the C64 has no
 * __interrupt handlers). Its voices 1-3 are SID 1's: the melody, the bass
 * and the drums, the whole tune on a stock C64. Built for a C64 Ultimate
 * (make MACHINE=c64u: -DC64U), sid_detect() finds the other SIDs its menu
 * maps (UltiSIDs, sockets: $D420-$D7E0) and voices 4-6 (harmony, a pad, an
 * arpeggio) sound on the second; without one they play silently. The
 * screen shows the SIDs found and each voice's note (tune_note).
 * SPACE stops / starts the tune, RUN/STOP ends it.
 */
#include <audio_sid.h>
#include <audio_tune.h>
#include <c64.h>
#include <conio.h>
#include "music.h"

#define VOICES 6

static const char *const NAMES[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const PARTS[VOICES] = {"MELODY", "BASS", "DRUMS", "HARMONY", "PAD", "ARPEGGIO"};

/* the next frame: the raster at line 251, past the screen's last row */
static void next_frame(void) {
    while (VIC.raster == 251) ;
    while (VIC.raster != 251) ;
}

static void show_note(unsigned char v, unsigned char chips) {
    unsigned char n = tune_note(v);
    gotoxy(16, 8 + v);
    if (v / 3 >= chips) cputs("(NO SID)  ");
    else if (n == 0xFF) cputs("--        ");
    else cprintf("%-2s%u       ", NAMES[n % 12], n / 12 - 1);
}

int main(void) {
    unsigned char v, chips, playing = 1;
    char c;
#ifdef __C64U__
    chips = sid_detect();
#else
    chips = 1;
#endif
    sid_init();
    VIC.border = COLOR_BLUE;
    VIC.bgcolor0 = COLOR_BLACK;
    textcolor(COLOR_WHITE);
    clrscr();
    cputs("SID TUNES\r\n\r\n");
    cprintf("SIDS: %u (%u VOICES)\r\n\r\n", chips, chips * 3);
    cputs("SPACE: STOP/START  RUN/STOP: END\r\n");
    for (v = 0; v < VOICES; v++) {
        gotoxy(2, 8 + v);
        cprintf("%u %s", v + 1, PARTS[v]);
    }
    tune_play(tune_song);
    for (;;) {
        next_frame();
        if (playing) tune_update();
        for (v = 0; v < VOICES; v++) show_note(v, chips);
        if (kbhit()) {
            c = cgetc();
            if (c == 3) break;                  /* RUN/STOP */
            if (c == ' ') {
                playing = !playing;
                if (playing) tune_play(tune_song);
                else tune_stop();
            }
        }
    }
    tune_stop();
    sid_init();
    clrscr();
    return 0;
}
