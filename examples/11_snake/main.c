/* Snake fuer ein oder zwei Spieler. Spieler 1 lenkt mit den Pfeiltasten,
   Spieler 2 mit WASD oder dem Joystick am M008. Gefressenes bringt Punkte,
   wer an die Mauer oder eine Schlange stoesst, verliert ein Leben. */
#include <stdint.h>
#include <stdlib.h>
#include "KClib.h"

#define SCREEN_COLS     40
#define SCREEN_ROWS     32

/* Spielfeld innerhalb der Mauer, Zeile 0 zeigt den Stand */
#define WALL_LEFT       0
#define WALL_RIGHT      (SCREEN_COLS - 1)
#define WALL_TOP        1
#define WALL_BOTTOM     (SCREEN_ROWS - 1)
#define FIELD_COLS      (WALL_RIGHT - WALL_LEFT - 1)
#define FIELD_ROWS      (WALL_BOTTOM - WALL_TOP - 1)

#define PLAYERS         2
#define RING            256     /* Indizes sind uint8_t und laufen um */
#define MAX_LENGTH      (RING - 1)
#define START_LENGTH    4
#define LIVES_DUEL      3
#define LIVES_SINGLE    1

/* Start: Spalte des Schwanzendes, Zeile; Spieler 2 laeuft nach links */
#define START_X1        6
#define START_Y1        10
#define START_X2        (SCREEN_COLS - 1 - START_X1)
#define START_Y2        22
#define SPAWN_CLEAR     8       /* freie Felder vor dem Kopf */
#define SPAWN_WAIT      6       /* Schritte, bis die Schlange losfaehrt */

/* Bilder je Schritt: alle ITEMS_PER_LEVEL Treffer eines weniger */
#define DELAY_START     8
#define DELAY_MIN       3
#define ITEMS_PER_LEVEL 5

#define TILE_EMPTY      0
#define TILE_WALL       1
#define TILE_BODY       2
#define TILE_HEAD       3
#define TILE_APPLE      4
#define TILE_CHERRY     5
#define TILE_STAR       6
#define TILE_BLOCK      7
#define TILE_HEART      8
#define TILE_COUNT      9
#define TILE_BYTES      8

/* Gegenstaende auf dem Feld: Anteil in Zehnteln, Punkte, Lebensdauer */
#define ITEMS           3
#define ITEM_ROLL       10
#define ROLL_APPLE      6
#define ROLL_CHERRY     9
#define POINTS_APPLE    1
#define POINTS_CHERRY   3
#define POINTS_STAR     5
#define STAR_STEPS      45

#define CAOS_BLACK      0
#define CAOS_RED        2
#define CAOS_PURPLE     3
#define CAOS_GREEN      4
#define CAOS_TURQUOISE  5
#define CAOS_YELLOW     6
#define CAOS_WHITE      7

#define COLOR_TEXT      KC_COLOR(CAOS_WHITE, CAOS_BLACK)
#define COLOR_TITLE     KC_COLOR(CAOS_YELLOW, CAOS_BLACK)
#define COLOR_WALL      KC_COLOR(CAOS_WHITE, CAOS_BLACK)
#define COLOR_PLAYER1   KC_COLOR(CAOS_GREEN, CAOS_BLACK)
#define COLOR_PLAYER2   KC_COLOR(CAOS_TURQUOISE, CAOS_BLACK)
#define COLOR_APPLE     KC_COLOR(CAOS_RED, CAOS_BLACK)
#define COLOR_CHERRY    KC_COLOR(CAOS_PURPLE, CAOS_BLACK)
#define COLOR_STAR      KC_COLOR(CAOS_YELLOW, CAOS_BLACK)
#define COLOR_HEART     KC_COLOR(CAOS_RED, CAOS_BLACK)

#define KEY_QUIT        'Q'
#define KEY_SINGLE      '1'
#define KEY_DUEL        '2'
#define KEY_UP2         'W'
#define KEY_LEFT2       'A'
#define KEY_DOWN2       'S'
#define KEY_RIGHT2      'D'
#define LOWER_CASE      0x20    /* mit Shift kommen Kleinbuchstaben */
#define VOLUME          10

/* Statuszeile */
#define SCORE_DIGITS    4
#define DECIMAL         10
#define RECORD_X        34
#define SINGLE_SCORE_X  8
#define LABEL1_X        1
#define SCORE1_X        4
#define LIVES1_X        9
#define LIVES2_X        28
#define SCORE2_X        32
#define LABEL2_X        37

#define TEXT_SCORE      "PUNKTE"
#define TEXT_RECORD     "REKORD"
#define TEXT_P1         "P1"
#define TEXT_P2         "P2"
#define TEXT_SINGLE     "1  EIN SPIELER"
#define TEXT_DUEL       "2  ZWEI SPIELER"
#define TEXT_QUIT       "Q  ENDE"
#define TEXT_KEYS1      "SPIELER 1: PFEILTASTEN"
#define TEXT_KEYS2      "SPIELER 2: WASD ODER JOYSTICK"
#define TEXT_BREAK      "BRK: ABBRECHEN"
#define TEXT_OVER       " GAME OVER "
#define TEXT_WIN1       " SPIELER 1 GEWINNT "
#define TEXT_WIN2       " SPIELER 2 GEWINNT "
#define TEXT_DRAW       " UNENTSCHIEDEN "
#define TEXT_AGAIN      " LEERTASTE: MENUE "

#define MENU_X          12
#define MENU_Y          17
#define KEYS_X          5
#define KEYS_Y          25
#define END_Y           13
#define AGAIN_Y         16
#define CENTERED(text)  ((uint8_t)((SCREEN_COLS - sizeof(text) + 1) >> 1))

/* Schriftzug SNAKE aus Bloecken */
#define LETTERS         5
#define LETTER_COLS     5
#define LETTER_ROWS     5
#define LETTER_STEP     (LETTER_COLS + 1)
#define LOGO_X          5
#define LOGO_Y          6

/* Bahn der Intro-Schlange: Rechteck mit Wellen nach aussen. Die Kanten muessen
   ein ungerades Vielfaches von WAVE lang sein, damit die Ecken anschliessen. */
#define PATH_LEFT       3
#define PATH_RIGHT      36
#define PATH_TOP        3
#define PATH_BOTTOM     12
#define WAVE            3
#define INTRO_LENGTH    30
#define INTRO_DELAY     3

/* Richtungen paarweise, so ist die Gegenrichtung richtung ^ 1 */
#define DIR_LEFT        0
#define DIR_RIGHT       1
#define DIR_UP          2
#define DIR_DOWN        3
#define DIR_OPPOSITE    1
#define TURN_QUEUE      2       /* schnelle Doppelkurven nicht verlieren */

/* Dauern in Bildern; die Pause trennt gleiche Toene */
#define GAP             2
#define EIGHTH          10
#define QUARTER         (EIGHTH << 1)
#define NOTE(hz, frames) KC_NOTE(hz, (frames) - GAP), KC_REST(GAP)
#define N(hz, eighths)  NOTE(hz, (eighths) * EIGHTH)
/* Tonhoehen in Hz */
#define A4              440
#define B4              494
#define C5              523
#define D5              587
#define E5              659
#define F5              698
#define G5              784
#define A5              880

typedef struct {
    uint8_t x, y;
} cell;

typedef struct {
    uint8_t head, tail;                 /* Indizes in den Ringpuffer */
    uint8_t direction;
    uint8_t turns[TURN_QUEUE], turn_count;
    uint8_t lives, wait;
    unsigned int score;
    /* der anstehende Schritt */
    cell target;
    uint8_t moving, grows, eats, hit;
} snake;

typedef struct {
    cell at;
    uint8_t tile, age;
} item;

static const uint8_t tiles[TILE_COUNT * TILE_BYTES] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0x91, 0x91, 0xFF, 0xFF, 0x89, 0x89, 0xFF,
    0x00, 0x7E, 0x66, 0x5A, 0x5A, 0x66, 0x7E, 0x00,
    0x3C, 0x7E, 0x99, 0xBB, 0xFF, 0xFF, 0x7E, 0x3C,
    0x08, 0x10, 0x6C, 0xFE, 0xFA, 0xFA, 0x74, 0x28,
    0x06, 0x08, 0x14, 0x22, 0x66, 0xFF, 0xFF, 0x66,
    0x10, 0x10, 0x38, 0xFE, 0x7C, 0x38, 0x6C, 0x44,
    0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0x00,
    0x00, 0x6C, 0xFE, 0xFE, 0x7C, 0x38, 0x10, 0x00,
};

/* S N A K E, je Zeile 5 Bit, hoechstes links */
static const uint8_t logo[LETTERS][LETTER_ROWS] = {
    { 0x0F, 0x10, 0x0E, 0x01, 0x1E },
    { 0x11, 0x19, 0x15, 0x13, 0x11 },
    { 0x0E, 0x11, 0x1F, 0x11, 0x11 },
    { 0x11, 0x12, 0x1C, 0x12, 0x11 },
    { 0x1F, 0x10, 0x1E, 0x10, 0x1F },
};

/* Korobeiniki, russisches Volkslied; je Zeile ein Takt */
static const KC_note melody[] = {
    N(E5, 2), N(B4, 1), N(C5, 1), N(D5, 2), N(C5, 1), N(B4, 1),
    N(A4, 2), N(A4, 1), N(C5, 1), N(E5, 2), N(D5, 1), N(C5, 1),
    N(B4, 3), N(C5, 1), N(D5, 2), N(E5, 2),
    N(C5, 2), N(A4, 2), N(A4, 4),
    KC_REST(EIGHTH), N(D5, 2), N(F5, 1), N(A5, 2), N(G5, 1), N(F5, 1),
    N(E5, 3), N(C5, 1), N(E5, 2), N(D5, 1), N(C5, 1),
    N(B4, 2), N(B4, 1), N(C5, 1), N(D5, 2), N(E5, 2),
    N(C5, 2), N(A4, 2), N(A4, 2), KC_REST(QUARTER),
    KC_LOOP
};
static const KC_note sound_eat[] = {
    KC_NOTE(660, 3), KC_NOTE(990, 5), KC_END
};
static const KC_note sound_crash[] = {
    KC_NOTE(330, 6), KC_NOTE(220, 6), KC_NOTE(150, 8), KC_NOTE(90, 16), KC_END
};

static uint8_t board[SCREEN_ROWS][SCREEN_COLS];   /* Kachel je Zelle */
static cell bodies[PLAYERS][RING];      /* im Intro ist bodies[0] die Bahn */
static snake snakes[PLAYERS];
static item items[ITEMS];
static uint8_t players, delay, eaten;
static uint8_t key, joy_pressed;        /* Eingaben dieses Bildes */
static unsigned int record;

static void draw(uint8_t x, uint8_t y, uint8_t tile, uint8_t color)
{
    board[y][x] = tile;
    KC_setTile(x, y, tile);
    KC_setColor(x, y, color);
}

static uint8_t player_color(uint8_t player)
{
    return player ? COLOR_PLAYER2 : COLOR_PLAYER1;
}

static void print_colored(uint8_t x, uint8_t y, const char *text,
                          uint8_t color)
{
    KC_print(x, y, text);
    for (; *text; text++)
        KC_setColor(x++, y, color);
}

static void print_number(uint8_t x, unsigned int value, uint8_t color)
{
    char text[SCORE_DIGITS + 1];

    text[SCORE_DIGITS] = 0;
    for (uint8_t i = SCORE_DIGITS; i--; value /= DECIMAL)
        text[i] = (char)('0' + value % DECIMAL);
    print_colored(x, 0, text, color);
}

/* Ein Bild warten, Ton weiterfuehren, Eingaben lesen. */
static void next_frame(void)
{
    static uint8_t joy_before;

    KC_waitFrame();
    KC_soundUpdate();
    key = KC_getKeyPressed();
    if (key >= 'a' && key <= 'z')
        key -= LOWER_CASE;
    uint8_t joy = KC_getJoystick();
    joy_pressed = joy & (uint8_t)~joy_before;
    joy_before = joy;
}

static void start_music(void)
{
    KC_playMusic(KC_RIGHT, melody);
}

static uint8_t path_length;

static void add_path(uint8_t x, uint8_t y)
{
    bodies[0][path_length].x = x;
    bodies[0][path_length].y = y;
    path_length++;
}

/* Eine Kante ab (x, y) in Richtung (dx, dy), Wellenberge um (ox, oy). Wo die
   Welle springt, fuellt eine Zusatzzelle die Luecke. */
static void add_edge(uint8_t x, uint8_t y, int8_t dx, int8_t dy,
                     int8_t ox, int8_t oy, uint8_t length)
{
    uint8_t out = 0;

    for (uint8_t i = 0; i < length; i++, x += dx, y += dy) {
        uint8_t wave = (i / WAVE) & 1;

        if (wave != out) {
            add_path((uint8_t)(x + (out ? ox : 0)),
                     (uint8_t)(y + (out ? oy : 0)));
            out = wave;
        }
        add_path((uint8_t)(x + (out ? ox : 0)), (uint8_t)(y + (out ? oy : 0)));
    }
}

static void clear_screen(void)
{
    KC_clear(COLOR_TEXT);
    for (uint8_t y = 0; y < SCREEN_ROWS; y++)
        for (uint8_t x = 0; x < SCREEN_COLS; x++)
            board[y][x] = TILE_EMPTY;
}

static void draw_intro(void)
{
    clear_screen();
    for (uint8_t letter = 0; letter < LETTERS; letter++) {
        uint8_t left = (uint8_t)(LOGO_X + letter * LETTER_STEP);

        for (uint8_t row = 0; row < LETTER_ROWS; row++) {
            uint8_t bits = logo[letter][row];

            for (uint8_t col = LETTER_COLS; col--; bits >>= 1)
                if (bits & 1)
                    draw((uint8_t)(left + col), (uint8_t)(LOGO_Y + row),
                         TILE_BLOCK, COLOR_TITLE);
        }
    }
    KC_print(MENU_X, MENU_Y, TEXT_SINGLE);
    KC_print(MENU_X, MENU_Y + 2, TEXT_DUEL);
    KC_print(MENU_X, MENU_Y + 4, TEXT_QUIT);
    print_colored(KEYS_X, KEYS_Y, TEXT_KEYS1, COLOR_PLAYER1);
    print_colored(KEYS_X, KEYS_Y + 2, TEXT_KEYS2, COLOR_PLAYER2);
    KC_print(KEYS_X, KEYS_Y + 4, TEXT_BREAK);

    path_length = 0;
    add_edge(PATH_LEFT, PATH_TOP, 1, 0, 0, -1, PATH_RIGHT - PATH_LEFT);
    add_edge(PATH_RIGHT, PATH_TOP, 0, 1, 1, 0, PATH_BOTTOM - PATH_TOP);
    add_edge(PATH_RIGHT, PATH_BOTTOM, -1, 0, 0, 1, PATH_RIGHT - PATH_LEFT);
    add_edge(PATH_LEFT, PATH_BOTTOM, 0, -1, -1, 0, PATH_BOTTOM - PATH_TOP);
}

/* Die Schlange ein Feld weiter auf der geschlossenen Bahn */
static void animate_intro(void)
{
    static uint8_t front;
    unsigned int back = (unsigned int)front + path_length - INTRO_LENGTH;
    uint8_t next = (uint8_t)(front + 1);

    if (back >= path_length)
        back -= path_length;
    if (next >= path_length)
        next = 0;
    cell *c = &bodies[0][back];
    draw(c->x, c->y, TILE_EMPTY, COLOR_TEXT);
    c = &bodies[0][front];
    draw(c->x, c->y, TILE_BODY, COLOR_PLAYER1);
    front = next;
    c = &bodies[0][front];
    draw(c->x, c->y, TILE_HEAD, COLOR_PLAYER1);
}

/* Intro mit Auswahl. 0 = beenden, sonst Zahl der Spieler. */
static uint8_t menu(void)
{
    static unsigned int seed;
    uint8_t frames = 0;

    draw_intro();
    start_music();
    for (;;) {
        next_frame();
        seed++;                         /* die Wartezeit setzt den Zufall */
        if (key == KEY_QUIT)
            return 0;
        if (key == KEY_SINGLE || key == KEY_DUEL) {
            srand(seed);
            return key == KEY_DUEL ? PLAYERS : 1;
        }
        if (++frames == INTRO_DELAY) {
            frames = 0;
            animate_intro();
        }
    }
}

static void place_item(item *it)
{
    uint8_t x, y;

    do {
        x = (uint8_t)(WALL_LEFT + 1 + rand() % FIELD_COLS);
        y = (uint8_t)(WALL_TOP + 1 + rand() % FIELD_ROWS);
    } while (board[y][x] != TILE_EMPTY);
    it->at.x = x;
    it->at.y = y;
    it->age = 0;

    uint8_t roll = (uint8_t)(rand() % ITEM_ROLL);
    if (roll < ROLL_APPLE) {
        it->tile = TILE_APPLE;
        draw(x, y, TILE_APPLE, COLOR_APPLE);
    } else if (roll < ROLL_CHERRY) {
        it->tile = TILE_CHERRY;
        draw(x, y, TILE_CHERRY, COLOR_CHERRY);
    } else {
        it->tile = TILE_STAR;
        draw(x, y, TILE_STAR, COLOR_STAR);
    }
}

static uint8_t points(uint8_t tile)
{
    if (tile == TILE_APPLE)
        return POINTS_APPLE;
    return tile == TILE_CHERRY ? POINTS_CHERRY : POINTS_STAR;
}

static void show_lives(uint8_t player)
{
    uint8_t x = player ? LIVES2_X : LIVES1_X;

    for (uint8_t i = 0; i < LIVES_DUEL; i++)
        draw((uint8_t)(x + i), 0,
             i < snakes[player].lives ? TILE_HEART : TILE_EMPTY, COLOR_HEART);
}

static void show_score(uint8_t player)
{
    unsigned int score = snakes[player].score;

    if (players == 1) {
        print_number(SINGLE_SCORE_X, score, COLOR_TEXT);
        if (score > record)
            record = score;
        print_number(RECORD_X, record, COLOR_TEXT);
    } else {
        print_number(player ? SCORE2_X : SCORE1_X, score,
                     player_color(player));
    }
}

/* Passt eine waagerechte Schlange samt Anlauf in diese Zeile? */
static uint8_t row_free(uint8_t x, uint8_t y, int8_t dx)
{
    for (uint8_t i = 0; i < START_LENGTH + SPAWN_CLEAR; i++, x += dx)
        if (board[y][x] != TILE_EMPTY)
            return 0;
    return 1;
}

/* Setzt die Schlange an ihren Startplatz oder in die naechste freie Zeile. */
static void spawn(uint8_t player)
{
    snake *s = &snakes[player];
    uint8_t x = player ? START_X2 : START_X1;
    uint8_t y = player ? START_Y2 : START_Y1;
    int8_t dx = player ? -1 : 1;

    for (uint8_t i = 0; i < FIELD_ROWS && !row_free(x, y, dx); i++)
        if (++y == WALL_BOTTOM)
            y = WALL_TOP + 1;

    s->direction = player ? DIR_LEFT : DIR_RIGHT;
    s->turn_count = 0;
    s->wait = SPAWN_WAIT;
    s->tail = 0;
    s->head = START_LENGTH - 1;
    for (uint8_t i = 0; i < START_LENGTH; i++, x += dx) {
        bodies[player][i].x = x;
        bodies[player][i].y = y;
        draw(x, y, i == START_LENGTH - 1 ? TILE_HEAD : TILE_BODY,
             player_color(player));
    }
}

static void remove_snake(uint8_t player)
{
    snake *s = &snakes[player];

    for (uint8_t i = s->tail; ; i++) {
        draw(bodies[player][i].x, bodies[player][i].y, TILE_EMPTY, COLOR_TEXT);
        if (i == s->head)
            break;
    }
}

static void new_game(void)
{
    clear_screen();
    for (uint8_t x = WALL_LEFT; x <= WALL_RIGHT; x++) {
        draw(x, WALL_TOP, TILE_WALL, COLOR_WALL);
        draw(x, WALL_BOTTOM, TILE_WALL, COLOR_WALL);
    }
    for (uint8_t y = WALL_TOP + 1; y < WALL_BOTTOM; y++) {
        draw(WALL_LEFT, y, TILE_WALL, COLOR_WALL);
        draw(WALL_RIGHT, y, TILE_WALL, COLOR_WALL);
    }

    if (players == 1) {
        KC_print(LABEL1_X, 0, TEXT_SCORE);
        KC_print(RECORD_X - sizeof(TEXT_RECORD), 0, TEXT_RECORD);
    } else {
        print_colored(LABEL1_X, 0, TEXT_P1, COLOR_PLAYER1);
        print_colored(LABEL2_X, 0, TEXT_P2, COLOR_PLAYER2);
    }
    for (uint8_t p = 0; p < players; p++) {
        snakes[p].score = 0;
        snakes[p].lives = players == 1 ? LIVES_SINGLE : LIVES_DUEL;
        show_score(p);
        if (players > 1)
            show_lives(p);
        spawn(p);
    }
    for (uint8_t i = 0; i < ITEMS; i++)
        place_item(&items[i]);
    delay = DELAY_START;
    eaten = 0;
}

static void turn(uint8_t player, uint8_t wanted)
{
    snake *s = &snakes[player];

    if (s->turn_count == TURN_QUEUE)
        return;
    uint8_t last = s->turn_count ? s->turns[s->turn_count - 1] : s->direction;
    if (wanted != last && wanted != (last ^ DIR_OPPOSITE))
        s->turns[s->turn_count++] = wanted;
}

/* Tasten und Joystick auf die Spieler verteilen. Allein geht alles drei. */
static void steer(void)
{
    uint8_t second = players - 1;       /* allein: Spieler 1 */

    switch (key) {
    case KC_KEY_LEFT:  turn(0, DIR_LEFT); break;
    case KC_KEY_RIGHT: turn(0, DIR_RIGHT); break;
    case KC_KEY_UP:    turn(0, DIR_UP); break;
    case KC_KEY_DOWN:  turn(0, DIR_DOWN); break;
    case KEY_LEFT2:    turn(second, DIR_LEFT); break;
    case KEY_RIGHT2:   turn(second, DIR_RIGHT); break;
    case KEY_UP2:      turn(second, DIR_UP); break;
    case KEY_DOWN2:    turn(second, DIR_DOWN); break;
    }
    if (joy_pressed & KC_JOY_LEFT)  turn(second, DIR_LEFT);
    if (joy_pressed & KC_JOY_RIGHT) turn(second, DIR_RIGHT);
    if (joy_pressed & KC_JOY_UP)    turn(second, DIR_UP);
    if (joy_pressed & KC_JOY_DOWN)  turn(second, DIR_DOWN);
}

static void plan_move(uint8_t player)
{
    snake *s = &snakes[player];

    s->moving = 0;
    s->hit = 0;
    if (!s->lives)
        return;
    if (s->wait) {
        s->wait--;
        return;
    }
    s->moving = 1;
    if (s->turn_count) {
        s->direction = s->turns[0];
        s->turns[0] = s->turns[1];
        s->turn_count--;
    }
    s->target = bodies[player][s->head];
    if (s->direction == DIR_LEFT)       s->target.x--;
    else if (s->direction == DIR_RIGHT) s->target.x++;
    else if (s->direction == DIR_UP)    s->target.y--;
    else                                s->target.y++;

    uint8_t tile = board[s->target.y][s->target.x];
    s->eats = tile >= TILE_APPLE && tile <= TILE_STAR ? tile : TILE_EMPTY;
    s->grows = s->eats && (uint8_t)(s->head - s->tail) < MAX_LENGTH - 1;
}

/* Ein Schwanzende, das gleich weiterrueckt, darf betreten werden. */
static uint8_t is_vacating(cell c)
{
    for (uint8_t p = 0; p < players; p++) {
        snake *s = &snakes[p];

        if (s->moving && !s->grows && bodies[p][s->tail].x == c.x
            && bodies[p][s->tail].y == c.y)
            return 1;
    }
    return 0;
}

static void check_move(uint8_t player)
{
    snake *s = &snakes[player];

    if (!s->moving)
        return;
    uint8_t tile = board[s->target.y][s->target.x];
    if (tile == TILE_WALL
        || ((tile == TILE_BODY || tile == TILE_HEAD) && !is_vacating(s->target)))
        s->hit = 1;
    for (uint8_t p = 0; p < players; p++)       /* Kopf an Kopf */
        if (p != player && snakes[p].moving
            && snakes[p].target.x == s->target.x
            && snakes[p].target.y == s->target.y)
            s->hit = 1;
}

static void eat(uint8_t player)
{
    snake *s = &snakes[player];

    s->score += points(s->eats);
    show_score(player);
    KC_playEffect(KC_LEFT, sound_eat);
    if (++eaten == ITEMS_PER_LEVEL) {
        eaten = 0;
        if (delay > DELAY_MIN)
            delay--;
    }
    for (uint8_t i = 0; i < ITEMS; i++)
        if (items[i].at.x == s->target.x && items[i].at.y == s->target.y)
            place_item(&items[i]);
}

/* Alle Schlangen gleichzeitig: erst pruefen, dann zeichnen. */
static void step(void)
{
    for (uint8_t p = 0; p < players; p++)
        plan_move(p);
    for (uint8_t p = 0; p < players; p++)
        check_move(p);

    for (uint8_t p = 0; p < players; p++) {
        snake *s = &snakes[p];

        if (!s->moving)
            continue;
        if (s->hit) {
            remove_snake(p);
            s->lives--;
            if (players > 1)
                show_lives(p);
            KC_playEffect(KC_LEFT, sound_crash);
            continue;
        }
        draw(bodies[p][s->head].x, bodies[p][s->head].y, TILE_BODY,
             player_color(p));
        if (!s->grows) {
            draw(bodies[p][s->tail].x, bodies[p][s->tail].y, TILE_EMPTY,
                 COLOR_TEXT);
            s->tail++;
        }
    }
    /* Koepfe erst jetzt, alle Schwanzenden sind frei */
    for (uint8_t p = 0; p < players; p++) {
        snake *s = &snakes[p];

        if (!s->moving || s->hit)
            continue;
        s->head++;
        bodies[p][s->head] = s->target;
        draw(s->target.x, s->target.y, TILE_HEAD, player_color(p));
    }
    for (uint8_t p = 0; p < players; p++) {
        snake *s = &snakes[p];

        if (!s->moving)
            continue;
        if (!s->hit && s->eats)
            eat(p);
        else if (s->hit && s->lives)
            spawn(p);
    }

    for (uint8_t i = 0; i < ITEMS; i++) {
        item *it = &items[i];

        if (it->tile == TILE_STAR && ++it->age == STAR_STEPS) {
            draw(it->at.x, it->at.y, TILE_EMPTY, COLOR_TEXT);
            place_item(it);
        }
    }
}

/* Bis keiner mehr Leben hat. 0 = abgebrochen. */
static uint8_t play(void)
{
    uint8_t frames = 0;

    for (;;) {
        next_frame();
        if (key == KC_KEY_BRK || (players == 1 && key == KEY_QUIT))
            return 0;
        steer();
        if (++frames < delay)
            continue;
        frames = 0;
        step();
        if (!snakes[0].lives && (players == 1 || !snakes[1].lives))
            return 1;
    }
}

static void show_result(void)
{
    if (players == 1)
        print_colored(CENTERED(TEXT_OVER), END_Y, TEXT_OVER, COLOR_TITLE);
    else if (snakes[0].score > snakes[1].score)
        print_colored(CENTERED(TEXT_WIN1), END_Y, TEXT_WIN1, COLOR_PLAYER1);
    else if (snakes[1].score > snakes[0].score)
        print_colored(CENTERED(TEXT_WIN2), END_Y, TEXT_WIN2, COLOR_PLAYER2);
    else
        print_colored(CENTERED(TEXT_DRAW), END_Y, TEXT_DRAW, COLOR_TITLE);
    print_colored(CENTERED(TEXT_AGAIN), AGAIN_Y, TEXT_AGAIN, COLOR_TEXT);
}

void main(void)
{
    KC_init();
    KC_loadTiles(tiles, TILE_EMPTY, TILE_COUNT);
    KC_setVolume(VOLUME);

    for (;;) {
        players = menu();
        if (!players)
            break;
        new_game();
        start_music();
        uint8_t finished = play();
        KC_stopMusic();
        if (!finished)
            continue;                   /* zurueck ins Menue */
        show_result();
        do
            next_frame();
        while (key != KC_KEY_SPACE && !(joy_pressed & KC_JOY_FIRE));
    }
}
