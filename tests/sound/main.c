/* Feste Toene zum Messen; jede Stufe wartet auf eine Taste. */
#include "KClib.h"

void main(void)
{
    KC_setVolume(12);
    KC_tone(KC_RIGHT, 124);              /* Vorteiler 16 */
    KC_tone(KC_LEFT, 1600);              /* Vorteiler 256, Konstante 100 */
    KC_waitKey();
    KC_tone(KC_RIGHT, 256);              /* Grenzfall: Konstante 0 */
    KC_tone(KC_LEFT, 0);                 /* aus */
    KC_waitKey();
}
