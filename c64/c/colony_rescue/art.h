/* art.h: the sprites and tiles of art.c */
#pragma once

#define SPR_SHIP_R 0
#define SPR_SHIP_L 1
#define SPR_BEAM 2
#define SPR_RAIDER 3
#define SPR_HUNTER 4
#define SPR_PERSON 5
#define SPR_BOOM1 6
#define SPR_BOOM2 7
#define SPR_COUNT 8

#define T_STAR1 0x40
#define T_STAR2 0x41
#define T_BODY 0x42
#define T_PEAK 0x43
#define T_UP 0x44
#define T_DOWN 0x45
#define T_FLAT 0x46
#define T_GROUND 0x47
#define T_PAD 0x48
#define T_DOME_L 0x49
#define T_DOME_R 0x4A
#define T_PERSON 0x4B
#define T_SC_SHIP 0x4C
#define T_SC_FOE 0x4D
#define T_SC_MAN 0x4E
#define T_SC_BASE 0x4F
#define T_SC_EDGE 0x50
#define T_SC_VIEW 0x51
#define TILE_FIRST 0x40
#define TILE_COUNT 18

extern const unsigned char sprite_art[SPR_COUNT][64];
extern const unsigned char tile_art[TILE_COUNT][8];
