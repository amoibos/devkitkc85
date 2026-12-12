/* Tonleiter auf dem rechten Kanal, danach ein Zweiklang. */
#include "KClib.h"

static const unsigned int scale[] = {
    KC_DIVIDER(262), KC_DIVIDER(294), KC_DIVIDER(330), KC_DIVIDER(349),
    KC_DIVIDER(392), KC_DIVIDER(440), KC_DIVIDER(494), KC_DIVIDER(523),
};

static void wait(unsigned char frames)
{
    while (frames--)
        KC_waitFrame();
}

void main(void)
{
    unsigned char i;

    KC_setVolume(10);
    for (i = 0; i < 8; i++) {
        KC_tone(KC_RIGHT, scale[i]);
        wait(15);
    }
    KC_tone(KC_RIGHT, scale[0]);
    KC_tone(KC_LEFT, scale[4]);
    wait(50);
    KC_silence();
}
