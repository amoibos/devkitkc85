/* Sprites an Grenzfaellen; das Bild wird Pixel fuer Pixel verglichen. */
#include "KClib.h"

static const unsigned char background[] = {
    0x81, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x81,
};

/* absichtlich unsymmetrisch */
static const unsigned char arrow_data[] = {
    0x80, 0x01,  0xC0, 0x00,  0xE0, 0x00,  0xF0, 0x0F,
    0xF8, 0x00,  0xFC, 0x00,  0xFE, 0x00,  0xFF, 0xFF,
    0xAA, 0x55,  0x12, 0x34,  0x80, 0x03,
};
static const KC_sprite arrow = { 2, 11, arrow_data };

static const unsigned char bar_data[] = {
    0xFF, 0x00, 0xF0, 0x0F,  0x80, 0x00, 0x00, 0x01,  0xDE, 0xAD, 0xBE, 0xEF,
};
static const KC_sprite bar = { 4, 3, bar_data };

void main(void)
{
    unsigned char x, y, i;

    KC_init();
    KC_clear(KC_COLOR(7, 1));
    KC_loadTiles(background, 0, 1);
    for (y = 0; y < 32; y++)
        for (x = 0; x < 40; x++)
            KC_setTile(x, y, 0);

    for (i = 0; i < 8; i++)                     /* alle Verschiebungen */
        KC_drawSprite(8 + i * 33, 5 + i * 3, &arrow);
    for (i = 0; i < 8; i++)                     /* Grenze Spalte 31/32 */
        KC_drawSprite(236 + i * 5, 50 + i * 14, &bar);
    KC_drawSprite(256, 170, &arrow);            /* beginnt in Spalte 32 */
    KC_drawSprite(309, 180, &arrow);            /* rechts abgeschnitten */
    KC_drawSprite(300, 200, &bar);
    KC_drawSprite(100, 250, &arrow);            /* unten abgeschnitten */
    KC_drawSprite(320, 10, &arrow);             /* ausserhalb: nichts */
    KC_drawSprite(50, 100, &arrow);             /* zeichnen und loeschen */
    KC_eraseSprite(50, 100, &arrow);
    KC_drawSprite(60, 120, &arrow);             /* Ueberlappung */
    KC_drawSprite(63, 123, &arrow);
    KC_waitKey();
}
