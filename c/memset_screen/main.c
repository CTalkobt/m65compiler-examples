/* memset_screen — Fill screen with each character 0-255.
 *
 * Demonstrates memset with direct screen RAM writes. Portable: the MEGA65's
 * 80x25 screen at $0800, or the C64's 40x25 at $0400 (make MACHINE=c64).
 */

#include <string.h>
#ifdef __C64__
#include <c64.h>
#define SCREEN  ((char *)C64_SCREEN)
#define SCRSIZE (40 * 25)
#define VREG_BORDER VIC.border
#define VREG_BG0    VIC.bgcolor0
#else
#include <mega65.h>
#define SCREEN  ((char *)0x0800)
#define SCRSIZE (80 * 25)
#endif

int main() {
    unsigned char ch;

    VREG_BORDER = COLOR_BLUE;
    VREG_BG0 = COLOR_BLACK;

    for (ch = 0; ; ch++) {
        memset(SCREEN, ch, SCRSIZE);
        if (ch >= 255) break;
    }

    return 0;
}
