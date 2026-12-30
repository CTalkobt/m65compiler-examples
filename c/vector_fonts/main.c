/* vector_fonts — the toolchain's Hershey vector fonts drawn by <tgi.h>
 *
 * Four of the fonts the toolchain ships (font45 path; lib/cc45/fonts) are on this program's disk as USR files, with
 * the fonts' COPYING: their licence wants its acknowledgements to go with the font data. Each is loaded with
 * tgi_load_vectorfont, a line drawn in it, and freed; the last line is futural at text scale 2. A key ends it
 * (VF_CHECK: no key), then the text screen says how many fonts were drawn.
 */
#include <conio.h>
#include <stdio.h>
#include <tgi.h>

static const char *const FILES[] = {"futural.vfn", "timesr.vfn", "scripts.vfn", "gothiceng.vfn"};
static const char *const LINES[] = {"Futural: sans", "Timesr: roman", "Scripts: script", "Gothiceng"};

/* a line of text in the font in file, at y; 1 when the font loaded */
static unsigned char line(const char *file, unsigned scale, int y, const char *text) {
    const tgi_vectorfont *f = tgi_load_vectorfont(file);
    if (!f) return 0;
    tgi_install_vectorfont(f);
    tgi_settextstyle(scale, scale, TGI_TEXT_HORIZONTAL, TGI_FONT_VECTOR);
    tgi_outtextxy(8, y, text);
    tgi_free_vectorfont(f);
    return 1;
}

int main(void) {
    unsigned char i, drawn = 0;
    unsigned char err = tgi_install(tgi_static_stddrv);
    if (err != TGI_ERR_OK) {
        printf("tgi_install: %s\n", tgi_geterrormsg(err));
        return 1;
    }
    tgi_init();
    tgi_clear();
    tgi_setcolor(TGI_COLOR_WHITE);
    for (i = 0; i < 4; i++) drawn += line(FILES[i], 0x100, 34 + 34 * i, LINES[i]);
    tgi_setcolor(TGI_COLOR_YELLOW);
#ifdef __C64__
    line("futural.vfn", 0x200, 190, "C64");     /* (make MACHINE=c64: the C64's hires screen) */
#else
    line("futural.vfn", 0x200, 190, "MEGA65");
#endif
#ifndef VF_CHECK
    while (!kbhit()) ;
    cgetc();
#endif
    tgi_uninstall();
    printf("%u/4 vector fonts drawn\n", drawn);
    return 0;
}
