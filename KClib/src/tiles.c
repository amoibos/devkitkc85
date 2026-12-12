#include "KClib.h"

/* auch von KC_setTile (settile.s) gelesen: Zeiger, first, count */
struct {
    const unsigned char *bits;
    unsigned char first;
    unsigned char count;
} kc_blocks[KC_TILE_BLOCKS];

void KC_loadTiles(const unsigned char *tiles, unsigned char first,
                  unsigned char count)
{
    unsigned char i;

    for (i = 0; i < KC_TILE_BLOCKS; i++) {
        if (!kc_blocks[i].count || kc_blocks[i].first == first) {
            kc_blocks[i].bits = tiles;
            kc_blocks[i].first = first;
            kc_blocks[i].count = count;
            return;
        }
    }
}
