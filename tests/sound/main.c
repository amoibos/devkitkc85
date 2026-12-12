/* fixed notes for measuring; every stage waits for a key */
#include "KClib.h"

void main(void)
{
    KC_setVolume(12);
    KC_tone(KC_RIGHT, 124);              /* prescaler 16 */
    KC_tone(KC_LEFT, 1600);              /* prescaler 256, constant 100 */
    KC_waitKey();
    KC_tone(KC_RIGHT, 256);              /* limit case: constant 0 */
    KC_tone(KC_LEFT, 0);                 /* off */
    KC_waitKey();
}
