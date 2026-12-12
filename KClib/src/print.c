#include "KClib.h"

void KC_puts(const char *text)
{
    while (*text)
        KC_putchar(*text++);
}
