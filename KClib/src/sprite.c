#include "KClib.h"

/* read and modified by sprite_asm.s */
const unsigned char *kc_spr_data;
unsigned char kc_spr_width, kc_spr_height, kc_spr_column, kc_spr_y;
unsigned char kc_spr_shift, kc_spr_visible;

void kc_sprite_run(void);

void KC_drawSprite(unsigned int x, unsigned char y, const KC_sprite *sprite)
{
    unsigned char columns;

    if (x >= 320 || !sprite->height || !sprite->width
        || sprite->width > KC_SPRITE_MAX_WIDTH)
        return;

    kc_spr_data = sprite->data;
    kc_spr_width = sprite->width;
    kc_spr_y = y;
    kc_spr_column = (unsigned char)(x >> 3);
    kc_spr_shift = (unsigned char)x & 7;

    /* clip at the right and bottom edge */
    columns = sprite->width + (kc_spr_shift ? 1 : 0);
    if (columns > 40 - kc_spr_column)
        columns = 40 - kc_spr_column;
    kc_spr_visible = columns;
    kc_spr_height = sprite->height;
    if ((unsigned int)y + kc_spr_height > 256)
        kc_spr_height = (unsigned char)(256 - y);

    kc_sprite_run();
}
