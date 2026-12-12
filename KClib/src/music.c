/* Player: one music and one effect track per channel. The timer is only
   touched when the audible note changes. */
#include "KClib.h"

typedef struct {
    const KC_note *start;
    const KC_note *next;                /* 0 = track off */
    unsigned int divider;               /* current note */
    unsigned char left;                 /* remaining duration in frames */
} track;

static track music[2], effect[2];

static void start(track *t, const KC_note *notes)
{
    t->start = t->next = notes;
    t->divider = 0;
    t->left = 0;
}

/* advance one frame; returns 1 if the note of the track has changed */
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
            /* effect just ended, or a new note of the music */
            KC_tone(ch, music[ch].divider);
        }
    }
}
