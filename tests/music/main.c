/* Der Abspieler wird von Hand weitergeschaltet; nach jedem Schritt prueft
   der Emulatortest die Toene beider Kanaele. */
#include "KClib.h"

static const KC_note a[] = { KC_NOTE(440, 200), KC_END };
static const KC_note low[] = { KC_NOTE(220, 200), KC_END };
static const KC_note fx3[] = { KC_NOTE(880, 3), KC_END };
static const KC_note fx5[] = { KC_NOTE(880, 5), KC_END };
static const KC_note two[] = { KC_NOTE(440, 3), KC_NOTE(660, 100), KC_END };
static const KC_note loop[] = { KC_NOTE(330, 2), KC_NOTE(262, 2), KC_LOOP };
static const KC_note brief[] = { KC_NOTE(440, 2), KC_END };

static void run(unsigned char n)
{
    while (n--)
        KC_soundUpdate();
}

void main(void)
{
    KC_setVolume(10);
    KC_playMusic(KC_RIGHT, a);
    KC_playMusic(KC_LEFT, low);
    run(1);                     KC_waitKey();   /* 440, 220 */
    KC_playEffect(KC_RIGHT, fx3);
    run(1);                     KC_waitKey();   /* 880, 220 */
    run(3);                     KC_waitKey();   /* 440, 220 */
    KC_playMusic(KC_RIGHT, two);
    KC_playEffect(KC_RIGHT, fx5);
    run(5);                     KC_waitKey();   /* 880, 220 */
    run(1);                     KC_waitKey();   /* 660, 220 */
    KC_playMusic(KC_LEFT, loop);
    run(5);                     KC_waitKey();   /* 660, 330 */
    run(2);                     KC_waitKey();   /* 660, 262 */
    KC_playMusic(KC_LEFT, brief);
    run(3);                     KC_waitKey();   /* 660, aus */
    KC_stopMusic();             KC_waitKey();   /* aus, aus */
}
