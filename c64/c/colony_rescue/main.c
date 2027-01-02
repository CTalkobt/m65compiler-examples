/* Colony Rescue: a horizontally scrolling rescue shooter for the C64.
 *
 * Raiders drop out of the sky to carry off the colonists walking on the
 * planet. Shoot them down; catch a colonist as they fall, or land beside one
 * to pick them up, and fly them back to the base (up to three at a time).
 * A raider that gets away with a colonist turns into a hunter.
 *
 * What it shows of the C64 and cc45 --target=c64:
 *  - <c64.h>'s VIC-II, SID and CIA structures, used directly;
 *  - a screen split without interrupts: the main loop waits for raster
 *    lines, so the score bar and scanner stay still while the playfield
 *    scrolls a pixel at a time ($D016's fine scroll, a column at a time
 *    through the screen);
 *  - the VIC-II moved to bank 3 ($C000): the screen, 8 sprite images and a
 *    character set made of the ROM's letters (__c64_charrom) and tiles of
 *    its own;
 *  - 8 hardware sprites: the ship, its laser, five raiders and a colonist,
 *    and the VIC-II's collision register ($D01E) to pick the ones to test;
 *  - 50 frames a second in about 19,000 cycles: the screen rows drawn only
 *    when they change, through pointers the 6502 indexes with Y, and the
 *    frame's work placed around the raster beam;
 *  - three SID voices for the laser, explosions and the pickup tunes;
 *  - the joystick in port 2 ($DC00).
 *
 * With no joystick moved, a demo plays itself.
 *
 * (In cc45 a plain int and char are unsigned unless -fsigned-default is
 * given: the values here that go below zero are declared signed.)
 */
#include <c64.h>
#include <string.h>
#include "art.h"

/* the C64 library's character ROM reader (lib/c64/charrom.s45) */
__fastcall__ void __c64_charrom(void *dst, unsigned src, unsigned char n);

/* ---- The memory the VIC-II sees: bank 3, $C000-$FFFF ----
 * Arrays at fixed addresses (#pragma section): screen[ROW * 40 + i] is then
 * one sta screen+offset,y, where a pointer constant plus an index would be
 * added up at run time. */
#pragma section("VIDEO", 0xC000)
#pragma section("COLOUR", 0xD800)
__section("VIDEO") unsigned char screen[1024];          /* $C000; sprite pointers at +$3F8 */
__section("VIDEO") unsigned char sprite_mem[1024];      /* $C400: 16 images of 64 bytes */
__section("VIDEO") unsigned char charset[2048];         /* $C800 */
__section("COLOUR") unsigned char colram[1000];         /* $D800: colour RAM */
#define SCREEN     screen
#define SPR_PTRS   (screen + 0x3F8)
#define SPR_DATA   0xC400
#define CHARSET    charset
#define COLRAM     colram

/* ---- The screen ---- */
#define ROW_HUD     0       /* the title, wave and score */
#define ROW_SCAN    1       /* the scanner: rows 1 (the sky) and 2 (the ground) */
#define ROW_SPLIT   3       /* blank: the fine scroll changes here */
#define ROW_SKY     4
#define STAR_LAYERS 3       /* stars in rows 7, 11 and 15 */
#define ROW_TERRAIN 20      /* rows 20-24: mountains, colonists, the ground */
#define ROW_PEOPLE  23
#define ROW_GROUND  24
#define SCAN_COL    4       /* the scanner's 32 cells, columns 4-35 */

#define LINE_SPLIT  (51 + 8 * ROW_SPLIT + 1)   /* the raster line in row 3 */
#define LINE_BOTTOM 250                        /* below the screen */

/* ---- The world: 2048 pixels round, 256 columns ---- */
#define WORLD_W     2048u
#define WMASK       2047u
#define WCOLS       256
#define BASE_C      24                  /* the base's first column */
#define BASE_X      (BASE_C * 8)

/* screen pixels: the ship's top from SHIP_TOP to SHIP_LANDED (it stands on
   the ground, the top of row 24, there) */
#define SHIP_TOP    28
#define SHIP_LANDED 179
#define GROUND_Y    192
#define RAIDER_GRAB 173                 /* a raider's y when it reaches a colonist */

/* joystick bits (pressed = 1) */
#define J_UP    1
#define J_DOWN  2
#define J_LEFT  4
#define J_RIGHT 8
#define J_FIRE  16

/* hardware sprites */
#define HW_SHIP   0
#define HW_BEAM   1
#define HW_RAIDER 2                     /* 2-6 */
#define HW_PERSON 7

#define N_RAIDERS 5
#define N_PEOPLE  8
#define MAX_CARRY 3

enum { R_OFF, R_SEEK, R_DESCEND, R_LIFT, R_HUNT, R_BOOM };
enum { P_WALK, P_TAKEN, P_FALL, P_CARRIED, P_SAFE, P_LOST };
enum { MODE_TITLE, MODE_DEMO, MODE_PLAY };

typedef struct {
    unsigned x;             /* world x of the sprite's left edge */
    signed y;                  /* screen y of its top */
    signed char vx, vy;
    unsigned char state, timer, hunter;
} raider_t;

typedef struct {
    unsigned x;             /* world x (the person's left edge) */
    signed y;                  /* screen y while falling; vy in 1/16 pixels */
    signed vy;
    signed top;                /* where the fall began */
    signed char dir;
    unsigned char state;
} person_t;

/* __striped: each field its own array of 5 or 8 bytes, so raiders[i].x is
   lda raiders+off,x: no multiply by the struct's size, no pointer */
static __striped raider_t raiders[N_RAIDERS];
static __striped person_t people[N_PEOPLE];

static unsigned char heights[WCOLS];
/* the planet as rows of 256 columns and 40 more (the first 40 again), so
   the 40 on the screen are always in a row: t + cam_col, indexed like the
   screen row (lda (t),y / sta screen+K,y) */
#define TABLE (WCOLS + 40)
static unsigned char stars0[TABLE], stars1[TABLE], stars2[TABLE];
static unsigned char ground0[TABLE], ground1[TABLE], ground2[TABLE], ground3[TABLE], ground4[TABLE];
static unsigned char colour3[TABLE], colour4[TABLE];   /* the colours of rows 23 and 24 */
static unsigned char * const ground_rows[5] = { ground0, ground1, ground2, ground3, ground4 };
static unsigned char * const star_rows[STAR_LAYERS] = { stars0, stars1, stars2 };

static unsigned ship_xs;        /* world x in 1/16 pixels, 0-32767 */
static signed ship_y;
static signed ship_vx;             /* 1/16 pixels a frame */
static unsigned char facing;    /* 1: right */
static unsigned char ship_dead; /* frames until it comes back */
static unsigned char ship_safe; /* frames it can't be hit */
static unsigned char lives, carried, wave;
static unsigned saved, lost;
static unsigned score;          /* in tens of points */
static unsigned char to_spawn, spawn_timer;
static signed char taker = -1;  /* the raider carrying a colonist */
static signed char faller = -1; /* the colonist falling */

static unsigned beam_x;
static signed beam_y;
static signed char beam_v;
static unsigned char beam_life;

static unsigned cam;            /* the world x at the screen's left edge */
static unsigned char cam_col = 255, fine;
static unsigned char mode, frame, hud_dirty;
static unsigned char hw_hits;   /* $D01E: the sprites that touched in the last frame */
static unsigned char people_dirty = 1;   /* the colonists' row to draw again */
static unsigned char scan_due;
static unsigned char ground_dirty = 1;   /* the ground rows: the view moved a column */
static unsigned char last_joy, demo_joy;
static unsigned title_timer;
static unsigned seed = 0x1D2B;

/* ---- Small helpers ---- */

/* row * 40 from a table: the 6502 has no multiply, and the library's costs
   a hundred cycles or more */
static const unsigned row40[25] = {
    0, 40, 80, 120, 160, 200, 240, 280, 320, 360, 400, 440, 480,
    520, 560, 600, 640, 680, 720, 760, 800, 840, 880, 920, 960
};
static const unsigned char bit[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };

/* a 16-bit Galois LFSR: a shift and an XOR (a multiply would be a library
   call on the 6502) */
static unsigned char rnd(void)
{
    unsigned char out = (unsigned char)seed & 1;
    seed >>= 1;
    if (out) seed ^= 0xB400;
    return (unsigned char)(seed ^ (seed >> 8));
}

/* a - b round the world, -1024..1023 */
static signed wdiff(unsigned a, unsigned b)
{
    signed d = (signed)((a - b) & WMASK);
    return d >= 1024 ? d - 2048 : d;
}

static unsigned char to_screen_code(char c)
{
    /* cc45's string literals are PETSCII: letters $C1-$DA, screen codes 1-26 */
    if (c >= 'A' && c <= 'Z') return (unsigned char)(c - ('A' - 1));
    return (unsigned char)c;            /* digits, space and punctuation */
}

static void text(unsigned char row, unsigned char col, const char *s, unsigned char color)
{
    unsigned off = row40[row] + col;
    while (*s) {
        SCREEN[off] = to_screen_code(*s++);
        COLRAM[off] = color;
        ++off;
    }
}

/* v in digits places (1-5), by subtracting powers of ten: no division */
static const unsigned pow10[5] = { 10000, 1000, 100, 10, 1 };

static void number(unsigned char row, unsigned char col, unsigned v, unsigned char digits)
{
    unsigned char *p = SCREEN + row40[row] + col;
    unsigned char i;
    for (i = 5 - digits; i < 5; ++i) {
        unsigned char d = '0';
        while (v >= pow10[i]) { v -= pow10[i]; ++d; }
        *p++ = d;
    }
}

static void clear_rows(unsigned char first, unsigned char last)
{
    memset(SCREEN + row40[first], ' ', row40[last - first + 1]);
}

/* ---- Sound: voice 1 the laser, 2 explosions, 3 tunes ---- */

static unsigned char laser_t, boom_t, tune_t, tune_kind;
static const unsigned tune_notes[2][4] = {
    { 0x1CD6, 0x2454, 0x2B34, 0 },      /* a pickup: C E G */
    { 0x2B34, 0x2454, 0x2B34, 0x3968 }, /* home: G E G C */
};

static void sound_init(void)
{
    memset((void *)0xD400, 0, 25);
    SID.mode_vol = 15;
    SID.voice[0].ad = 0x00; SID.voice[0].sr = 0xA0;
    SID.voice[1].ad = 0x0A; SID.voice[1].sr = 0x00;
    SID.voice[2].ad = 0x00; SID.voice[2].sr = 0x80;
    SID.voice[2].pw = 0x0800;
}

static void sfx_laser(void) { laser_t = 10; SID.voice[0].ctrl = SID_SAWTOOTH | SID_GATE; }
static void sfx_boom(void)  { boom_t = 3; SID.voice[1].freq = 0x0800; SID.voice[1].ctrl = SID_NOISE | SID_GATE; }
static void sfx_tune(unsigned char kind) { tune_kind = kind; tune_t = 24; }

static void sound_frame(void)
{
    if (laser_t) {
        SID.voice[0].freq = 0x1000 + laser_t * 0x0500u;
        if (--laser_t == 0) SID.voice[0].ctrl = SID_SAWTOOTH;
    }
    if (boom_t && --boom_t == 0) SID.voice[1].ctrl = SID_NOISE;
    if (tune_t) {
        --tune_t;
        if ((tune_t & 5) == 0) {
            unsigned f = tune_notes[tune_kind][3 - (tune_t >> 3)];
            if (f) {
                SID.voice[2].freq = f;
                SID.voice[2].ctrl = SID_PULSE | SID_GATE;
            }
        } else if ((tune_t & 5) == 4) {
            SID.voice[2].ctrl = SID_PULSE;
        }
    }
}

/* ---- The planet ---- */

static unsigned char top_tile(unsigned char c)
{
    unsigned char h = heights[c];
    unsigned char left = heights[(unsigned char)(c - 1)], right = heights[(unsigned char)(c + 1)];
    if (left < h && right < h) return T_PEAK;
    if (left < h) return T_UP;
    if (right < h) return T_DOWN;
    return T_FLAT;
}

static void make_planet(void)
{
    unsigned char c, level, h = 0;
    for (c = 0; ; ++c) {
        unsigned char r = rnd();
        if (r < 70 && h > 0) --h;
        else if (r > 185 && h < 4) ++h;
        heights[c] = h;
        for (level = 0; level < STAR_LAYERS; ++level) {
            unsigned char r2 = rnd();
            star_rows[level][c] = r2 < 30 ? T_STAR1 : r2 < 40 ? T_STAR2 : ' ';
        }
        if (c == 255) break;
    }
    /* flat round the base, and down to the ground where the world wraps:
       the slopes no steeper than a row a column */
    for (c = 0; ; ++c) {
        unsigned char d = c < BASE_C - 3 ? (unsigned char)(BASE_C - 3 - c)
                        : c > BASE_C + 6 ? (unsigned char)(c - BASE_C - 6) : 0;
        if (d > (unsigned char)(255 - c)) d = (unsigned char)(255 - c);
        if (heights[c] > d) heights[c] = d;
        if (c == 255) break;
    }
    for (c = 0; ; ++c) {
        for (level = 1; level <= 4; ++level) {
            unsigned char t = ' ';
            if (level < heights[c]) t = T_BODY;
            else if (level == heights[c]) t = top_tile(c);
            ground_rows[4 - level][c] = t;
        }
        ground4[c] = T_GROUND;
        if (c == 255) break;
    }
    memset(colour3, COLOR_BROWN, WCOLS);
    memset(colour4, COLOR_GREEN, WCOLS);
    for (c = 0; c < 4; ++c) { ground4[BASE_C + c] = T_PAD; colour4[BASE_C + c] = COLOR_CYAN; }
    colour3[BASE_C + 1] = colour3[BASE_C + 2] = COLOR_GRAY3;
    /* each table's first 40 columns again after its 256 */
    for (c = 0; c < STAR_LAYERS; ++c) memcpy(star_rows[c] + WCOLS, star_rows[c], 40);
    for (c = 0; c < 5; ++c) memcpy(ground_rows[c] + WCOLS, ground_rows[c], 40);
    memcpy(colour3 + WCOLS, colour3, 40);
    memcpy(colour4 + WCOLS, colour4, 40);
    ground3[BASE_C + 1] = T_DOME_L;
    ground3[BASE_C + 2] = T_DOME_R;
}

/* the sky and the ground when the view has moved a whole column: each
   screen address a constant, each row's byte from its table by the column */
/* row r of the screen and of colour RAM as arrays of their own: (a + K)[i]
   is sta a+K,y where cc45 adds a[K + i] up through a pointer */
#define SCR(row) (screen + (row) * 40)
#define COL(row) (colram + (row) * 40)
static void draw_stars(void)
{
    const unsigned char *a = stars0 + cam_col, *b = stars1 + cam_col, *c = stars2 + cam_col;
    unsigned char i;
    for (i = 0; i < 40; ++i) {
        SCR(7)[i] = a[i];
        SCR(11)[i] = b[i];
        SCR(15)[i] = c[i];
    }
}

static void draw_ground(void)
{
    const unsigned char *g0 = ground0 + cam_col, *g1 = ground1 + cam_col, *g2 = ground2 + cam_col;
    const unsigned char *g4 = ground4 + cam_col, *c4 = colour4 + cam_col;
    unsigned char i;
    for (i = 0; i < 40; ++i) {
        SCR(20)[i] = g0[i];
        SCR(21)[i] = g1[i];
        SCR(22)[i] = g2[i];
        SCR(24)[i] = g4[i];
        COL(ROW_GROUND)[i] = c4[i];
    }
}

/* the colonists' row: they walk */
static void draw_people(void)
{
    const unsigned char *g3 = ground3 + cam_col, *c3 = colour3 + cam_col;
    unsigned char i, c;
    for (i = 0; i < 40; ++i) {
        SCR(ROW_PEOPLE)[i] = g3[i];
        COL(ROW_PEOPLE)[i] = c3[i];
    }
    for (c = 0; c < N_PEOPLE; ++c) {
        if (people[c].state != P_WALK) continue;
        i = (unsigned char)((unsigned char)((people[c].x + 4) >> 3) - cam_col);
        if (i < 40) {
            SCR(ROW_PEOPLE)[i] = T_PERSON;
            COL(ROW_PEOPLE)[i] = COLOR_YELLOW;
        }
    }
}

/* the scanner: the whole planet in 32 cells of 64 pixels */
static void draw_scanner(void)
{
    unsigned char *sky = SCREEN + (ROW_SCAN * 40) + SCAN_COL;
    unsigned char *gnd = sky + 40;
    unsigned char *csky = COLRAM + (ROW_SCAN * 40) + SCAN_COL;
    unsigned char *cgnd = csky + 40;
    unsigned char i, c;
    memset(sky, ' ', 32);
    memset(gnd, T_SC_EDGE, 32);
    memset(cgnd, COLOR_GRAY1, 32);
    c = BASE_X >> 6;
    gnd[c] = T_SC_BASE; cgnd[c] = COLOR_CYAN;
    for (i = 0; i < N_PEOPLE; ++i) {
        unsigned char st = people[i].state;
        c = (unsigned char)(people[i].x >> 6) & 31;
        if (st == P_WALK) { gnd[c] = T_SC_MAN; cgnd[c] = COLOR_YELLOW; }
        else if (st == P_TAKEN || st == P_FALL) { sky[c] = T_SC_MAN; csky[c] = COLOR_YELLOW; }
    }
    for (i = 0; i < N_RAIDERS; ++i) {
        if (raiders[i].state == R_OFF || raiders[i].state == R_BOOM) continue;
        c = (unsigned char)(raiders[i].x >> 6) & 31;
        sky[c] = T_SC_FOE;
        csky[c] = raiders[i].hunter ? COLOR_PURPLE : COLOR_LIGHTGREEN;
    }
    if (!ship_dead) {
        c = (unsigned char)((ship_xs >> 4) >> 6) & 31;
        sky[c] = T_SC_SHIP; csky[c] = COLOR_WHITE;
    }
}

static void draw_hud(void)
{
    number(ROW_HUD, 31, score, 5);
    SCREEN[(ROW_HUD * 40) + 36] = '0';
    if (mode == MODE_DEMO) text(ROW_HUD, 17, "DEMO  ", COLOR_YELLOW);
    else if (mode == MODE_PLAY) { text(ROW_HUD, 17, "WAVE ", COLOR_GRAY3); number(ROW_HUD, 22, wave, 1); }
    else text(ROW_HUD, 17, "      ", COLOR_GRAY3);
    number(ROW_SCAN, 2, lives, 1);
    number(ROW_SCAN + 1, 2, carried, 1);
    number(ROW_SCAN, 37, saved > 99 ? 99 : saved, 2);
    number(ROW_SCAN + 1, 37, lost > 99 ? 99 : lost, 2);
}

/* ---- Sprites ---- */

static unsigned char spr_on, spr_x8;

static void sprite(unsigned char n, unsigned wx, signed y, unsigned char img, unsigned char color)
{
    unsigned hx = (wx - cam + 24) & WMASK;      /* the VIC-II's x: the screen at 24 */
    if (hx >= 368 || y < -20 || y > 200) return;
    VIC.spr[n].x = (unsigned char)hx;
    if (hx & 256) spr_x8 |= bit[n];
    VIC.spr[n].y = (unsigned char)(y + 50);
    SPR_PTRS[n] = (unsigned char)((SPR_DATA - 0xC000) / 64 + img);
    VIC.spr_color[n] = color;
    spr_on |= bit[n];
}

static void draw_sprites(void)
{
    unsigned char i;
    unsigned ship_x = ship_xs >> 4;
    spr_on = spr_x8 = 0;
    if (mode == MODE_TITLE) { VIC.spr_ena = 0; return; }
    if (!ship_dead && !(ship_safe & 4))
        sprite(HW_SHIP, ship_x, ship_y, facing ? SPR_SHIP_R : SPR_SHIP_L, COLOR_WHITE);
    if (beam_life)
        sprite(HW_BEAM, beam_x, beam_y, SPR_BEAM, (frame & 2) ? COLOR_YELLOW : COLOR_WHITE);
    for (i = 0; i < N_RAIDERS; ++i) {
        if (raiders[i].state == R_OFF) continue;
        if (raiders[i].state == R_BOOM)
            sprite(HW_RAIDER + i, raiders[i].x, raiders[i].y, raiders[i].timer > 8 ? SPR_BOOM1 : SPR_BOOM2, COLOR_ORANGE);
        else
            sprite(HW_RAIDER + i, raiders[i].x, raiders[i].y, raiders[i].hunter ? SPR_HUNTER : SPR_RAIDER,
                   raiders[i].hunter ? COLOR_PURPLE : COLOR_LIGHTGREEN);
    }
    /* the colonist sprite: one being carried off or falling, else those in the ship */
    if (taker >= 0) {
        sprite(HW_PERSON, raiders[(unsigned char)taker].x, raiders[(unsigned char)taker].y + 11, SPR_PERSON, COLOR_YELLOW);
    } else if (faller >= 0) {
        sprite(HW_PERSON, people[faller].x - 9, people[faller].y, SPR_PERSON, COLOR_YELLOW);
    } else if (carried && !ship_dead) {
        sprite(HW_PERSON, ship_x + (facing ? 0 : 2), ship_y + 13, SPR_PERSON, COLOR_YELLOW);
    }
    VIC.spr_x8 = spr_x8;
    VIC.spr_ena = spr_on;
}

/* ---- The game ---- */

static void add_score(unsigned tens) { score += tens; hud_dirty = 1; }

static void place_people(void)
{
    unsigned char i;
    for (i = 0; i < N_PEOPLE; ++i) {
        people[i].state = P_WALK;
        people_dirty = 1;
        /* spread round the planet, away from the base */
        people[i].x = (BASE_X + 160 + i * 230u + rnd()) & WMASK;
        people[i].dir = (rnd() & 1) ? (signed char)1 : (signed char)-1;
    }
    faller = -1;
}

static void start_wave(void)
{
    unsigned char i;
    ++wave;
    for (i = 0; i < N_RAIDERS; ++i) raiders[i].state = R_OFF;
    taker = -1;
    place_people();
    to_spawn = (unsigned char)(4 + wave * 2);
    if (to_spawn > 20) to_spawn = 20;
    spawn_timer = 60;
    hud_dirty = 1;
}

static void ship_reset(void)
{
    ship_xs = (BASE_X + 4) << 4;
    ship_y = 120;
    ship_vx = 0;
    facing = 1;
    ship_safe = 90;
    beam_life = 0;
}

static void start_game(unsigned char m)
{
    mode = m;
    lives = 3; carried = 0; wave = 0; saved = 0; lost = 0; score = 0;
    ship_dead = 0;
    ship_reset();
    clear_rows(ROW_SKY, ROW_TERRAIN - 1);
    cam_col = 255;                      /* the planet drawn again */
    start_wave();
}

static void spawn_raider(void)
{
    unsigned char i;
    for (i = 0; i < N_RAIDERS; ++i) {
        if (raiders[i].state != R_OFF) continue;
        /* somewhere out of sight, at least 300 pixels from the ship */
        raiders[i].x = ((ship_xs >> 4) + 300 + rnd() * 5u) & WMASK;
        raiders[i].y = 40 + (rnd() & 31);
        raiders[i].vx = (rnd() & 1) ? (signed char)1 : (signed char)-1;
        raiders[i].vy = 0;
        raiders[i].state = R_SEEK;
        raiders[i].hunter = 0;
        raiders[i].timer = rnd();
        --to_spawn;
        return;
    }
}

static void lose_person(unsigned char k)
{
    people[k].state = P_LOST;
    people_dirty = 1;
    ++lost;
    hud_dirty = 1;
}

static void kill_raider(unsigned char i)
{
    if (taker == (signed char)i) {
        /* its colonist falls from where it was */
        unsigned char k;
        for (k = 0; k < N_PEOPLE; ++k)
            if (people[k].state == P_TAKEN) {
                people[k].state = P_FALL;
                people[k].x = raiders[i].x + 9;
                people[k].y = raiders[i].y + 11;
                people[k].vy = 0;
                people[k].top = raiders[i].y + 11;
                faller = (signed char)k;
            }
        taker = -1;
    }
    add_score(raiders[i].hunter ? 20 : 15);
    raiders[i].state = R_BOOM;
    raiders[i].timer = 16;
    sfx_boom();
}

static void ship_hit(void)
{
    unsigned char k;
    ship_dead = 100;
    beam_life = 0;
    sfx_boom();
    /* the colonists aboard go with it */
    for (k = 0; k < N_PEOPLE; ++k)
        if (people[k].state == P_CARRIED) lose_person(k);
    carried = 0;
    hud_dirty = 1;
}

static void move_raiders(void)
{
    unsigned char i, k;
    unsigned ship_x = ship_xs >> 4;
    for (i = 0; i < N_RAIDERS; ++i) {
        switch (raiders[i].state) {
        case R_OFF:
            continue;
        case R_BOOM:
            if (--raiders[i].timer == 0) raiders[i].state = R_OFF;
            continue;
        case R_SEEK:
            /* cruise; pick a colonist below when nobody else is taking one */
            raiders[i].x = (raiders[i].x + raiders[i].vx) & WMASK;
            if ((++raiders[i].timer & 63) == 0) raiders[i].vx = -raiders[i].vx;
            raiders[i].y += (raiders[i].y < 70) ? (signed)1 : ((raiders[i].timer & 16) ? (signed)1 : (signed)-1);
            if (taker < 0 && (frame & 7) == i)
                for (k = 0; k < N_PEOPLE; ++k) {
                    signed d;
                    if (people[k].state != P_WALK) continue;
                    d = wdiff(people[k].x, raiders[i].x + 9);
                    if (d > -3 && d < 3) {
                        raiders[i].state = R_DESCEND;
                        taker = (signed char)i;
                        break;
                    }
                }
            break;
        case R_DESCEND:
            ++raiders[i].y;
            if (raiders[i].y >= RAIDER_GRAB) {
                for (k = 0; k < N_PEOPLE; ++k) {
                    signed d = wdiff(people[k].x, raiders[i].x + 9);
                    if (people[k].state == P_WALK && d > -6 && d < 6) { people[k].state = P_TAKEN; people_dirty = 1; break; }
                }
                if (k == N_PEOPLE) { raiders[i].state = R_SEEK; taker = -1; }   /* gone: look again */
                else raiders[i].state = R_LIFT;
            }
            break;
        case R_LIFT:
            if (frame & 1) --raiders[i].y;
            if (raiders[i].y < SHIP_TOP - 8) {
                /* away with them: the colonist is lost, the raider hunts */
                for (k = 0; k < N_PEOPLE; ++k)
                    if (people[k].state == P_TAKEN) lose_person(k);
                taker = -1;
                raiders[i].state = R_HUNT;
                raiders[i].hunter = 1;
            }
            break;
        case R_HUNT: {
            signed d = wdiff(ship_x, raiders[i].x);
            if (frame & 1) {
                raiders[i].x = (raiders[i].x + (d > 0 ? (signed)2 : (signed)-2)) & WMASK;
                raiders[i].y += (ship_y > raiders[i].y) ? (signed)1 : (signed)-1;
            }
            break;
        }
        }
        /* the VIC-II saw sprites touch ($D01E): only then the (slower) test of
           which ones. The ship runs into it: */
        if (!(hw_hits & bit[HW_RAIDER + i])) continue;
        if ((hw_hits & bit[HW_SHIP]) && !ship_dead && !ship_safe) {
            signed dx = wdiff(raiders[i].x, ship_x), dy = raiders[i].y - ship_y;
            if (dx > -24 && dx < 24 && dy > -14 && dy < 14) {
                kill_raider(i);
                ship_hit();
            }
        }
        /* the laser (it has moved on since the VIC-II drew it: a wider test) */
        if ((hw_hits & bit[HW_BEAM]) && beam_life && raiders[i].state != R_BOOM) {
            signed dx = wdiff(raiders[i].x + 3, beam_x), dy = (raiders[i].y + 4) - (beam_y + 8);
            if (dx > -32 && dx < 64 && dy <= 2 && dy > -10) {
                kill_raider(i);
                beam_life = 0;
            }
        }
    }
}

static void move_people(void)
{
    unsigned char k;
    unsigned ship_x = ship_xs >> 4;
    unsigned char landed = !ship_dead && ship_y >= SHIP_LANDED;
    for (k = 0; k < N_PEOPLE; ++k) {
        if (people[k].state == P_WALK) {
            if ((frame & 7) == k) {
                unsigned was = people[k].x >> 3;
                people[k].x = (people[k].x + people[k].dir) & WMASK;
                if ((people[k].x >> 3) != was) people_dirty = 1;
                if (rnd() < 8) people[k].dir = -people[k].dir;
            }
            /* the ship lands beside them: aboard */
            if (landed && carried < MAX_CARRY) {
                signed d = wdiff(people[k].x, ship_x);
                if (d > -4 && d < 24) {
                    people[k].state = P_CARRIED;
                    people_dirty = 1;
                    ++carried;
                    add_score(25);
                    sfx_tune(0);
                }
            }
        } else if (people[k].state == P_FALL) {
            /* a slow fall (to 1.5 pixels a frame): time to catch them */
            if (people[k].vy < 24) ++people[k].vy;
            people[k].y += people[k].vy >> 4;
            /* caught in the air: the ship and the colonist's sprite touched */
            if ((hw_hits & (bit[HW_SHIP] | bit[HW_PERSON])) == (bit[HW_SHIP] | bit[HW_PERSON])
                && !ship_dead && carried < MAX_CARRY) {
                signed dx = wdiff(people[k].x, ship_x), dy = people[k].y - ship_y;
                if (dx > -2 && dx < 24 && dy > -6 && dy < 14) {
                    people[k].state = P_CARRIED;
                    people_dirty = 1;
                    ++carried;
                    faller = -1;
                    add_score(50);
                    sfx_tune(0);
                    continue;
                }
            }
            if (people[k].y + 7 >= GROUND_Y) {
                faller = -1;
                /* from high up the fall kills them */
                if (GROUND_Y - people[k].top > 80) { lose_person(k); sfx_boom(); }
                else { people[k].state = P_WALK; people_dirty = 1; }
            }
        }
    }
    /* home: land on the base with colonists aboard */
    if (landed && carried) {
        signed d = wdiff(ship_x + 12, BASE_X + 16);
        if (d > -16 && d < 16) {
            for (k = 0; k < N_PEOPLE; ++k)
                if (people[k].state == P_CARRIED) { people[k].state = P_SAFE; ++saved; add_score(100); }
            carried = 0;
            sfx_tune(1);
            hud_dirty = 1;
        }
    }
}

static void move_ship(unsigned char joy)
{
    unsigned char fire = (joy & J_FIRE) && !(last_joy & J_FIRE);
    if (ship_dead) {
        if (--ship_dead == 0) {
            if (lives) --lives;
            if (!lives) {
                /* game over: the title again */
                mode = MODE_TITLE;
                title_timer = 0;
                hud_dirty = 1;
                return;
            }
            ship_reset();
            hud_dirty = 1;
        }
        return;
    }
    if (ship_safe) --ship_safe;
    if (joy & J_RIGHT) { ship_vx += 3; facing = 1; }
    else if (joy & J_LEFT) { ship_vx -= 3; facing = 0; }
    else if (ship_vx > 0) --ship_vx;
    else if (ship_vx < 0) ++ship_vx;
    if (ship_vx > 64) ship_vx = 64;
    if (ship_vx < -64) ship_vx = -64;
    if (joy & J_UP) ship_y -= 2;
    if (joy & J_DOWN) ship_y += 2;
    if (ship_y < SHIP_TOP) ship_y = SHIP_TOP;
    if (ship_y > SHIP_LANDED) ship_y = SHIP_LANDED;
    /* on the ground it doesn't fly along */
    if (ship_y == SHIP_LANDED && ship_vx) ship_vx -= ship_vx / 4;
    ship_xs = (ship_xs + ship_vx) & 0x7FFF;

    if (fire && !beam_life) {
        unsigned ship_x = ship_xs >> 4;
        beam_x = facing ? ship_x + 20 : (ship_x - 44) & WMASK;
        beam_y = ship_y;
        beam_v = (signed char)((facing ? (signed)10 : (signed)-10) + ship_vx / 16);
        beam_life = 14;
        sfx_laser();
    }
    if (beam_life) {
        --beam_life;
        beam_x = (beam_x + beam_v) & WMASK;
    }
}

/* the view follows the ship, a third of the screen behind it */
static void move_camera(void)
{
    unsigned want = ((ship_xs >> 4) + 12 - (facing ? 100 : 220)) & WMASK;
    signed d = wdiff(want, cam), step = d / 8;
    if (step == 0 && d) step = d > 0 ? (signed)1 : (signed)-1;
    cam = (cam + step) & WMASK;
}

/* the demo's pilot: the joystick it would push */
static unsigned char autopilot(void)
{
    unsigned ship_x = ship_xs >> 4;
    unsigned goal_x;
    signed goal_y, dx, dy;
    unsigned char joy = 0, i, shoot = 0;
    if (faller >= 0) {
        goal_x = people[faller].x - 10; goal_y = people[faller].y + 2;
    } else if (carried) {
        goal_x = BASE_X + 4; goal_y = SHIP_LANDED;
    } else {
        /* the raider carrying someone off, or the nearest */
        signed best = 2000;
        signed char pick = -1;
        for (i = 0; i < N_RAIDERS; ++i) {
            signed d;
            if (raiders[i].state == R_OFF || raiders[i].state == R_BOOM) continue;
            d = wdiff(raiders[i].x, ship_x);
            if (d < 0) d = -d;
            if ((signed char)i == taker) d = 0;
            if (d < best) { best = d; pick = (signed char)i; }
        }
        if (pick < 0) return 0;
        goal_x = raiders[pick].x; goal_y = raiders[pick].y - 2;
        shoot = 1;
    }
    dx = wdiff(goal_x, ship_x);
    dy = goal_y - ship_y;
    if (shoot) {
        /* keep a shooting distance, facing it */
        if (dx > 110) joy |= J_RIGHT;
        else if (dx < -110) joy |= J_LEFT;
        else if (dx > 0 && !facing) joy |= J_RIGHT;
        else if (dx < 0 && facing) joy |= J_LEFT;
        else if (dx > 0 && dx < 50) joy |= J_LEFT;
        else if (dx < 0 && dx > -50) joy |= J_RIGHT;
        if (dy > -6 && dy < 6 && ((dx > 0) == facing) && !beam_life) joy |= J_FIRE;
    } else {
        if (dx > 4) joy |= J_RIGHT;
        else if (dx < -4) joy |= J_LEFT;
    }
    if (dy > 1) joy |= J_DOWN;
    else if (dy < -1) joy |= J_UP;
    /* out of the way of anything close */
    for (i = 0; i < N_RAIDERS; ++i) {
        signed ax, ay;
        if (raiders[i].state == R_OFF || raiders[i].state == R_BOOM) continue;
        ax = wdiff(raiders[i].x, ship_x);
        ay = raiders[i].y - ship_y;
        if (ax > -44 && ax < 44 && ay > -20 && ay < 20) {
            joy &= (unsigned char)~(J_UP | J_DOWN);
            joy |= (ay > 0 || ship_y > SHIP_LANDED - 24) && ship_y > SHIP_TOP + 4 ? J_UP : J_DOWN;
            if (ax > -24 && ax < 24) {
                joy &= (unsigned char)~(J_LEFT | J_RIGHT | J_FIRE);
                joy |= ax > 0 ? J_LEFT : J_RIGHT;
            }
        }
    }
    return joy;
}

static unsigned char read_joystick(void)
{
    return (unsigned char)(~CIA1.pra & 0x1F);   /* port 2, active low */
}

/* ---- The screen set up ---- */

static void setup_screen(void)
{
    unsigned char i;
    VIC.border = COLOR_BLACK;
    VIC.bgcolor0 = COLOR_BLACK;
    VIC.spr_ena = 0;
    /* the ROM's upper-case set, then the tiles over its graphics characters */
    for (i = 0; i < 16; ++i)
        __c64_charrom(CHARSET + i * 128u, 0xD000 + i * 128u, 128);
    memcpy(CHARSET + TILE_FIRST * 8u, tile_art, sizeof tile_art);
    memcpy((void *)SPR_DATA, sprite_art, sizeof sprite_art);
    memset(SCREEN, ' ', 1000);
    memset(COLRAM, COLOR_GRAY2, 1000);
    VIC_BANK(3);
    VIC.addr = VIC_ADDR(0x0000, 0x0800);
    C64_SCREEN_PAGE = 0xC0;             /* the KERNAL's idea of the screen too */
    VIC.ctrl2 = 0;                      /* 38 columns: the scrolled edge hidden */
    VIC.spr_exp_x = 1 << HW_BEAM;
    VIC.spr_mcolor = 0;
    VIC.spr_bg_prio = 0;

    text(ROW_HUD, 1, "COLONY RESCUE", COLOR_CYAN);
    text(ROW_HUD, 25, "SCORE", COLOR_GRAY3);
    text(ROW_SCAN, 1, "S", COLOR_GRAY3);
    text(ROW_SCAN + 1, 1, "C", COLOR_GRAY3);
    text(ROW_SCAN, 36, "R", COLOR_GRAY3);
    text(ROW_SCAN + 1, 36, "L", COLOR_GRAY3);
    memset(COLRAM + (ROW_SKY * 40), COLOR_GRAY3, (ROW_TERRAIN - ROW_SKY) * 40u);
    memset(COLRAM + (ROW_TERRAIN * 40), COLOR_BROWN, 3 * 40u);
}

static void draw_title(void)
{
    clear_rows(ROW_SKY, ROW_TERRAIN - 1);
    text(6, 13, "COLONY RESCUE", COLOR_CYAN);
    text(9, 3, "RAIDERS ARE CARRYING OFF COLONISTS.", COLOR_GRAY3);
    text(10, 3, "SHOOT THEM, CATCH WHOEVER FALLS,", COLOR_GRAY3);
    text(11, 3, "LAND BESIDE PEOPLE TO PICK THEM UP", COLOR_GRAY3);
    text(12, 3, "AND FLY THEM HOME TO THE BASE.", COLOR_GRAY3);
    text(15, 6, "JOYSTICK IN PORT 2: PRESS FIRE", COLOR_YELLOW);
}

int main(void)
{
    unsigned char joy;
    setup_screen();
    sound_init();
    /* the KERNAL's interrupt without its keyboard scan and clock (the game
       reads only the joystick): $EA7E acknowledges CIA 1 and returns. Its
       high byte is $EA as before, so one write switches it safely. */
    *(volatile unsigned char *)0x0314 = 0x7E;
    make_planet();
    place_people();
    cam = BASE_X - 100;
    mode = MODE_TITLE;
    lives = 3;
    draw_title();
    hud_dirty = 1;

    for (;;) {
        /* below the screen: the score bar's scroll, then what the beam shows
           next. (Waiting for "at or past" the line, not for the line itself:
           a frame that ran long loses a few lines, not a whole frame.) */
        while (!(VIC.ctrl1 & VIC_RST8) && VIC.raster < LINE_BOTTOM) { }
        VIC.ctrl2 = 0;
        hw_hits = VIC.spr_coll;         /* reading it clears it for the next frame */
        ++frame;
        fine = (unsigned char)((0u - cam) & 7);
        draw_sprites();
        if (hud_dirty) { draw_hud(); hud_dirty = 0; }
        {
            unsigned char col = (unsigned char)((cam + 7) >> 3);
            if (col != cam_col) {
                cam_col = col;
                if (mode != MODE_TITLE) draw_stars();
                ground_dirty = 1;
            }
        }
        sound_frame();
        /* the raiders here, where the time before the split is to spare (the
           rest of the frame's work comes after it) */
        if (mode != MODE_TITLE) move_raiders();

        /* the playfield: the fine scroll from the split row on; the
           scanner now that the beam has drawn it */
        while ((VIC.ctrl1 & VIC_RST8) || VIC.raster < LINE_SPLIT) { }
        VIC.ctrl2 = fine;
        /* the ground rows now: the beam reaches them only at line 211 */
        /* the scanner every fourth frame, put off in a frame that draws the ground */
        ++scan_due;
        if (ground_dirty) { draw_ground(); ground_dirty = 0; people_dirty = 1; }
        else if (scan_due >= 4) { draw_scanner(); scan_due = 0; }
        if (people_dirty) { draw_people(); people_dirty = 0; }

        joy = read_joystick();
        if (mode == MODE_TITLE) {
            if ((joy & J_FIRE) && !(last_joy & J_FIRE)) start_game(MODE_PLAY);
            else if (++title_timer == 300) start_game(MODE_DEMO);
            else if (title_timer == 1) draw_title();
            move_people();
        } else {
            if (mode == MODE_DEMO) {
                if ((joy & J_FIRE) && !(last_joy & J_FIRE)) { last_joy = joy; start_game(MODE_PLAY); continue; }
                last_joy = 0;
                /* the pilot thinks every other frame */
                if (frame & 1) demo_joy = autopilot();
                joy = demo_joy;
            }
            move_ship(joy);
            if (mode == MODE_TITLE) { last_joy = joy; continue; }
            move_camera();
            move_people();
            if (to_spawn && --spawn_timer == 0) {
                spawn_raider();
                spawn_timer = (unsigned char)(90 - (wave > 8 ? 64 : wave * 8));
            }
            /* every raider down and nobody in the air or aboard: the next wave */
            if (!to_spawn && taker < 0 && faller < 0 && !carried) {
                unsigned char i, busy = 0;
                for (i = 0; i < N_RAIDERS; ++i) if (raiders[i].state != R_OFF) busy = 1;
                if (!busy) start_wave();
            }
        }
        last_joy = (mode == MODE_DEMO) ? last_joy : joy;
    }
}
