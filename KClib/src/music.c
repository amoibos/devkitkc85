/* Abspieler: je Kanal eine Musik- und eine Effektspur. Der Zeitgeber wird nur
   angefasst, wenn sich der hoerbare Ton aendert. */
#include "KClib.h"

typedef struct {
    const KC_note *start;
    const KC_note *next;                /* 0 = Spur aus */
    unsigned int divider;               /* laufender Ton */
    unsigned char left;                 /* Restdauer in Bildern */
} track;

static track music[2], effect[2];

static void start(track *t, const KC_note *notes)
{
    t->start = t->next = notes;
    t->divider = 0;
    t->left = 0;
}

/* ein Bild weiter; Ergebnis 1, wenn sich der Ton der Spur geaendert hat */
static unsigned char step(track *t, unsigned char may_loop)
{
    const KC_note *n = t->next;

    if (!n)
        return 0;
    if (t->left > 1) {
        t->left--;
        return 0;
    }
    if (!n->frames && n->divider && may_loop)
        n = t->start;
    if (!n->frames) {
        t->next = 0;
        t->divider = 0;
        return 1;
    }
    t->divider = n->divider;
    t->left = n->frames;
    t->next = n + 1;
    return 1;
}

void KC_playMusic(unsigned char channel, const KC_note *notes)
{
    start(&music[channel & 1], notes);
}

void KC_playEffect(unsigned char channel, const KC_note *notes)
{
    start(&effect[channel & 1], notes);
}

void KC_stopMusic(void)
{
    unsigned char ch;

    for (ch = 0; ch < 2; ch++) {
        start(&music[ch], 0);
        if (!effect[ch].next)
            KC_tone(ch, 0);
    }
}

void KC_soundUpdate(void)
{
    unsigned char ch, music_changed, effect_changed;

    for (ch = 0; ch < 2; ch++) {
        music_changed = step(&music[ch], 1);
        effect_changed = step(&effect[ch], 0);
        if (effect[ch].next) {
            if (effect_changed)
                KC_tone(ch, effect[ch].divider);
        } else if (effect_changed || music_changed) {
            /* Effekt gerade zu Ende oder neuer Ton der Musik */
            KC_tone(ch, music[ch].divider);
        }
    }
}
