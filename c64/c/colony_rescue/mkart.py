# Generates art.c: the sprites (24 x 21) and character tiles (8 x 8) from ASCII art.
SPR = {}
def spr(name, rows):
    rows = rows + ['.' * 24] * (21 - len(rows))
    assert len(rows) == 21, name
    SPR[name] = rows
def mirror(rows): return [r[::-1] for r in rows]

ship = [
 '........................',
 '........................',
 '........................',
 '........................',
 '.....XX.................',
 '.....XXXX...............',
 '.X...XXXXXXX............',
 'XXX.XXXXXXXXXXXXX.......',
 'XXXXXXXXXXXXXXXXXXXXXX..',
 'XXX.XXXXXXXXXXXXX.......',
 '.X...XXXXXXX............',
 '.....XXXX...............',
 '.....XX.................',
]
spr('ship_r', ship)
spr('ship_l', mirror(ship))
spr('beam', [
 '........................',
 '........................',
 '........................',
 '........................',
 '........................',
 '........................',
 '........................',
 '........................',
 'XXXXXXXXXXXXXXXXXXXXXXXX',
])
spr('raider', [
 '........................',
 '........................',
 '........................',
 '........................',
 '.......XXXXXXXX.........',
 '.....XXXXXXXXXXXX.......',
 '....XX.XXX..XXX.XX......',
 '...XXXXXXXXXXXXXXXX.....',
 '.....XX..XXXX..XX.......',
 '....XX...X..X...XX......',
 '...XX............XX.....',
])
spr('hunter', [
 '........................',
 '........................',
 '........................',
 '...X..............X.....',
 '....X....XXXX....X......',
 '.....XX.XXXXXX.XX.......',
 '....XXXXX.XX.XXXXX......',
 '...XXXXXXXXXXXXXXXX.....',
 '....XXXXX.XX.XXXXX......',
 '.....XX.XXXXXX.XX.......',
 '....X....XXXX....X......',
 '...X..............X.....',
])
spr('person', [
 '...........X............',
 '..........XXX...........',
 '...........X............',
 '.........XXXXX..........',
 '...........X............',
 '..........X.X...........',
 '.........X...X..........',
])
spr('boom1', [
 '........................',
 '........................',
 '........................',
 '........X.....X.........',
 '.....X....X.X....X......',
 '.......X.XXXXX.X........',
 '....X...XX.X.XX...X.....',
 '.......X.XXXXX.X........',
 '.....X....X.X....X......',
 '........X.....X.........',
])
spr('boom2', [
 '........................',
 '........................',
 '...X.......X.......X....',
 '........X.....X.........',
 '..X......................',
 '.......X.........X......',
 'X...........X..........X',
 '.......X.........X......',
 '..X.................X...',
 '........X.....X.........',
 '...X.......X.......X....',
])

CH = []   # (name, code, rows)
def ch(name, code, rows):
    assert len(rows) == 8 and all(len(r) == 8 for r in rows), name
    CH.append((name, code, rows))
ch('T_STAR1', 64, ['........','........','........','...X....','........','........','........','........'])
ch('T_STAR2', 65, ['........','...X....','........','.X.X.X..','........','...X....','........','........'])
ch('T_BODY', 66, ['X.X.X.X.','.X.X.X.X','X.X.X.X.','.X.X.X.X','X.X.X.X.','.X.X.X.X','X.X.X.X.','.X.X.X.X'])
ch('T_PEAK', 67, ['........','...XX...','..X.XX..','..X.X.X.','.X.X.X.X','.XX.X.X.','X.X.X.X.','.X.X.X.X'])
ch('T_UP', 68, ['.......X','......XX','.....X.X','....X.X.','...X.X.X','..X.X.X.','.X.X.X.X','X.X.X.X.'])
ch('T_DOWN', 69, ['X.......','XX......','X.X.....','.X.X....','X.X.X...','.X.X.X..','X.X.X.X.','.X.X.X.X'])
ch('T_FLAT', 70, ['XXXXXXXX','.X.X.X.X','X.X.X.X.','.X.X.X.X','X.X.X.X.','.X.X.X.X','X.X.X.X.','.X.X.X.X'])
ch('T_GROUND', 71, ['XXXXXXXX','X...X...','..X...X.','X.......','....X...','.X....X.','...X....','X.....X.'])
ch('T_PAD', 72, ['XXXXXXXX','XXXXXXXX','X.X.X.X.','XXXXXXXX','........','XX....XX','XX....XX','XX....XX'])
ch('T_DOME_L', 73, ['........','.....XXX','...XX...','..X.....','.X...XX.','.X..X..X','X...X..X','XXXXXXXX'])
ch('T_DOME_R', 74, ['........','XXX.....','...XX...','.....X..','.XX...X.','X..X..X.','X..X...X','XXXXXXXX'])
ch('T_PERSON', 75, ['...X....','..XXX...','...X....','.XXXXX..','...X....','..X.X...','.X...X..','........'])
ch('T_SC_SHIP', 76, ['........','........','XX......','XXXX....','XX......','........','........','........'])
ch('T_SC_FOE', 77, ['........','........','..XXXX..','.X.XX.X.','..XXXX..','........','........','........'])
ch('T_SC_MAN', 78, ['........','........','........','...X....','..XXX...','...X....','..X.X...','........'])
ch('T_SC_BASE', 79, ['........','........','........','..XXXX..','.XXXXXX.','XXXXXXXX','........','........'])
ch('T_SC_EDGE', 80, ['........','........','........','........','........','........','........','XXXXXXXX'])
ch('T_SC_VIEW', 81, ['XXXXXXXX','........','........','........','........','........','........','........'])

def bits(s): return int(s.replace('.', '0').replace('X', '1'), 2)
out = ['/* art.c: Colony Rescue\'s sprites and character tiles (made by mkart.py from the',
       ' * pictures in it: X a set pixel). */', '', '#include "art.h"', '']
out.append('const unsigned char sprite_art[SPR_COUNT][64] = {')
names = list(SPR)
for n in names:
    out.append('    { /* %s */' % n)
    for r in SPR[n]:
        b = [bits(r[i:i+8]) for i in (0, 8, 16)]
        out.append('        0x%02X, 0x%02X, 0x%02X, /* %s */' % (b[0], b[1], b[2], r))
    out.append('        0 },')
out.append('};'); out.append('')
out.append('const unsigned char tile_art[TILE_COUNT][8] = {')
for n, c, rows in CH:
    out.append('    { /* %s ($%02X) */ %s },' % (n, c, ', '.join('0x%02X' % bits(r) for r in rows)))
    out.append('    /* ' + ' '.join(rows) + ' */')
out.append('};')
open('art.c', 'w').write('\n'.join(out) + '\n')
h = ['/* art.h: the sprites and tiles of art.c */', '#pragma once', '']
for i, n in enumerate(names): h.append('#define SPR_%s %d' % (n.upper(), i))
h.append('#define SPR_COUNT %d' % len(names)); h.append('')
for n, c, rows in CH: h.append('#define %s 0x%02X' % (n, c))
h.append('#define TILE_FIRST 0x%02X' % CH[0][1]); h.append('#define TILE_COUNT %d' % len(CH)); h.append('')
h.append('extern const unsigned char sprite_art[SPR_COUNT][64];')
h.append('extern const unsigned char tile_art[TILE_COUNT][8];')
open('art.h', 'w').write('\n'.join(h) + '\n')
