/* Melody with accompaniment; space and enter trigger effects. */
#include "KClib.h"

#define T 16                            /* frames per quarter note */
#define N(hz, v)  KC_NOTE(hz, (v) * T - 2), KC_REST(2)

static const KC_note melody[] = {       /* German children's song "Alle meine Entchen" */
    N(523, 1), N(587, 1), N(659, 1), N(698, 1), N(784, 2), N(784, 2),
    N(880, 1), N(880, 1), N(880, 1), N(880, 1), N(784, 4),
    N(880, 1), N(880, 1), N(880, 1), N(880, 1), N(784, 4),
    N(698, 1), N(698, 1), N(698, 1), N(698, 1), N(659, 2), N(659, 2),
    N(587, 1), N(587, 1), N(587, 1), N(587, 1), N(523, 4),
    KC_LOOP
};
static const KC_note bass[] = {
    N(131, 2), N(196, 2), KC_LOOP
};
static const KC_note jump[] = {
    KC_NOTE(300, 2), KC_NOTE(400, 2), KC_NOTE(550, 2), KC_NOTE(750, 2),
    KC_NOTE(1000, 3), KC_END
};
static const KC_note coin[] = {
    KC_NOTE(988, 4), KC_NOTE(1319, 12), KC_END
};

void main(void)
{
    unsigned char key;

    KC_init();
    KC_clear(KC_COLOR(7, 1));
    KC_print(2, 2, "SPACE: JUMP");
    KC_print(2, 4, "ENTER: COIN");
    KC_print(2, 6, "Q:     QUIT");
    KC_setVolume(10);
    KC_playMusic(KC_RIGHT, melody);
    KC_playMusic(KC_LEFT, bass);
    for (;;) {
        KC_waitFrame();
        KC_soundUpdate();
        key = KC_getKeyPressed();
        if (key == KC_KEY_SPACE)
            KC_playEffect(KC_RIGHT, jump);
        else if (key == KC_KEY_ENTER)
            KC_playEffect(KC_LEFT, coin);
        else if (key == 'Q')
            break;
    }
}
