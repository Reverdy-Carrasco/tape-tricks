// tape tricks (OP-1 Field, OS 1.7.3) : les touches 4 (break), 5 (reverse) et 6 (chop) pendant la lecture.
//
// À l'origine, break tient une position « dans le temps » (0x11905a48) : elle part de la tête à l'appui, le pilote
// audio l'avance à chaque bloc (0x8f020208, avec le retour de boucle), et la lecture y saute au relâchement.
// Reverse et chop n'en ont pas : la lecture repart de là où ils ont laissé la tête.
//
//   S4 BREAK     IN TIME (par défaut) : reprend dans le temps, même après une flèche. FREE : reprend là où est la tête au
//                relâchement, après son inertie ou là où l'encodeur bleu ou une flèche l'a menée.
//   S5 REVERSE   FREE (par défaut) : comme à l'origine. IN TIME : reprend dans le temps, à une position à nous, avancée
//   S6 CHOP      par la même fonction du firmware, au sens de lecture d'avant l'appui.
//
// Break tenu, le firmware freine la bande jusqu'à l'arrêt : une flèche ne la fait pas bouger, mais sa vitesse passe
// dans la position dans le temps, qui devient fausse. Ici, la flèche entraîne la bande tant qu'elle est tenue, puis
// break la freine à nouveau ; la position garde la vitesse de lecture.
//
// Plusieurs touches tenues : le temps compte depuis la première, et le réglage de la dernière relâchée décide.
//
//   SHIFT+TRICKS OFF : SHIFT + touche ne fait rien, comme à l'origine. ON : elle fait le trick au réglage opposé à celui
//                du menu, pendant la lecture. SHIFT est lu à l'appui ; le relâcher ensuite ne change rien.
//
// À l'arrêt, tout reste d'origine. À l'enregistrement aussi, sauf si le pack out-in est là (version 4 ou plus) : avec
// lui la prise continue tout droit et ne suit plus la tête, les réglages y servent donc comme à la lecture. STOP
// pendant l'appui annule la reprise dans le temps, une prise aussi quand out-in n'est pas là. Les flèches (avance et retour rapides) ne l'annulent pas : la position
// continue à la vitesse de lecture, et la reprise attend que touches et flèches soient toutes relâchées. La
// lecture repart alors à sa place et à sa vitesse, sans l'élan qu'une flèche a pu laisser.
//
// Le thread des touches écrit l'appui, le pilote audio (qui l'interrompt) la position.

#include "build_r6e_card.h"

typedef int i32;
typedef unsigned int u32;
typedef unsigned char u8;

#define TRANSPORT    (*(volatile i32*)0x11905a04u)   // 0 arrêt, 1 enregistrement, 2 lecture, 3 avance rapide
#define TRAVEL       ((volatile i32*)0x11905a10u)          // deux mots : le chemin parcouru, la vitesse sans signe
#define HEAD         (*(const volatile i32*)0x11905a18u)   // 1/64 de frame
#define MOVE_ASKED   (*(const volatile i32*)0x848ce51cu)   // frame où aller, -1 : aucun
#define CHOPPING     (*(volatile u8*)0x11905a2du)          // tombe à 0 à la fin du segment après le relâchement
#define BREAK_TIME   (*(volatile i32*)0x11905a48u)         // la position dans le temps de break
#define TARGET_SPEED (*(volatile i32*)0x11905a58u)         // signée
#define FORWARD      (*(const volatile u8*)0x848ce524u)    // le sens résultant, reverse tenu compris ; 1 : avant
#define PLAY_REVERSE (*(const volatile u8*)0x849a8b65u)    // lecture lancée par SHIFT+PLAY
#define LOOP_ENGAGED (*(volatile u8*)0x11905a4eu)
#define LOOP_IN      (*(const volatile i32*)0x84c62220u)   // frames
#define LOOP_OUT     (*(const volatile i32*)0x84c62224u)
#define LOOP_SET     (*(const volatile u8*)0x11905a4du)
#define AT_ONCE      (*(volatile u8*)0x11905a4cu)          // 1 : prendre la vitesse visée sans inertie
#define TAPE_SPEED   (*(const volatile short*)0x84c62228u) // demi-tons, 1/1024
#define PLAY_STATE   (*(const volatile i32*)0x848ce528u)   // 8 : lecture, même pendant une avance rapide

typedef void (*TimeFn)(i32* speed, i32* ramp, i32 target, u32 standing);
typedef i32 (*SpeedFn)();
typedef i32 (*SpeedTableFn)(i32 semitones);
typedef void (*SetPositionFn)(i32 frame);
typedef void (*DownFn)();
#define STOCK_BREAK_DOWN   ((DownFn)0x8c0c1ae8u)
#define STOCK_REVERSE_DOWN ((DownFn)0x8c0c3a14u)
#define STOCK_CHOP_DOWN    ((DownFn)0x8c0c2010u)
#define STOCK_KEEP_TIME    ((TimeFn)0x8f020208u)
#define STOCK_SPEED        ((SpeedFn)0x8f01fc50u)     // la vitesse visée, horloge externe comprise
#define STOCK_SPEED_TABLE  ((SpeedTableFn)0x8f01fb3cu)
#define STOCK_SET_POSITION ((SetPositionFn)0x8f01ff94u)

enum { BREAK = 1, REVERSE = 2, CHOP = 4 };
enum { S4_BREAK = 0, S5_REVERSE = 1, S6_CHOP = 2, SHIFT_TRICKS = 3 };         // S4, S5, S6 : 0 est FREE, 1 est IN TIME
enum { RECORDING = 1, PLAYING = 2, WINDING = 3, STATE_PLAY = 8, WIND_SPEED = 0x40000000,
       WIND_RAMP = 0x0147ae14 };     // l'élan que le pilote donne à une flèche, sans break

extern "C" const Op1fCard op1f_card_tape_tricks OP1F_NAMED("op1f_card_tape_tricks");

// Le nom qu'offre out-in quand la prise a sa propre tête.
extern "C" const char op1f_out_in_heads_1 OP1F_NAMED("op1f_out_in_heads_1") __attribute__((weak));

static volatile u32 held;                     // les touches tenues
static volatile i32 in_time;         // 1 : `position` avance avec le temps
static volatile i32 position;        // 1/64 de frame, un bloc en avance : le saut attend un bloc, le temps d'un fondu
static volatile i32 ahead;           // 0 : ce bloc d'avance reste à prendre
static volatile i32 loop;            // la boucle retient `position`, où que soit la tête
static u32 timed;                    // les touches IN TIME enfoncées depuis la première
static u32 keeps;                    // les touches dont le dernier appui était IN TIME
static u32 shifted;                  // la touche que SHIFT + touche est en train d'enfoncer
static bool from_head;               // break, enfoncé en FREE, reprendra à la tête

extern "C" void tricks_block(i32 speed) asm("op1f_tricks_block");
extern "C" void tricks_brake(i32* speed, i32* ramp, i32 target, u32 standing) asm("op1f_tricks_brake");
extern "C" void tricks_down(u32 trick) asm("op1f_tricks_down");
extern "C" void tricks_up(u32 trick) asm("op1f_tricks_up");
extern "C" void tricks_shift(u32 trick) asm("op1f_tricks_shift");
extern "C" i32 tricks_break_up() asm("op1f_tricks_break_up");

// La lecture, ou une prise qui ne suit pas la tête.
static bool plays() {
    const i32 transport = TRANSPORT;
    return transport == PLAYING || (transport == RECORDING && &op1f_out_in_heads_1 != 0);
}

// Une flèche tenue pendant la lecture.
static bool winding() { return TRANSPORT == WINDING && PLAY_STATE == STATE_PLAY; }

static i32 size_of(i32 speed) { return speed < 0 ? -speed : speed; }

// La vitesse qu'aurait la lecture, sans son sens.
static i32 playing_speed(i32 speed) {
    if (TRANSPORT == WINDING) {
        const i32 target = TARGET_SPEED;
        TRANSPORT = PLAYING;
        TARGET_SPEED = STOCK_SPEED_TABLE(TAPE_SPEED >> 10);
        speed = STOCK_SPEED();
        TARGET_SPEED = target;
        TRANSPORT = WINDING;
    }
    return size_of(speed);
}

// La fonction de break ne fait revenir la boucle qu'au bloc suivant : sauter hors de la boucle la ferait quitter.
static i32 resume_at(i32 at, i32 looping) {
    if (looping) {
        const i32 frame = (i32)((u32)at >> 6);
        if (frame >= LOOP_OUT && !PLAY_REVERSE) return LOOP_IN << 6;
        if (frame <= LOOP_IN && PLAY_REVERSE) return LOOP_OUT << 6;
    }
    return at;
}

static void resume() {
    CHOPPING = 0;                    // sans attendre la fin du segment
    STOCK_SET_POSITION((i32)((u32)resume_at(position, loop) >> 6));
    AT_ONCE = 1;                     // une flèche a pu laisser de l'élan
    in_time = 0;
}

// Une fois par bloc, avant que le firmware ne lise la bande.
void tricks_block(i32 speed) {
    if (!in_time) return;
    if (!plays() && TRANSPORT != WINDING) {
        in_time = 0;
        return;
    }
    // Tout est relâché. La vitesse d'une flèche est remplacée juste après l'état du transport : l'attendre.
    if (!held && plays() && size_of(TARGET_SPEED) != WIND_SPEED) {
        resume();
        return;
    }
    speed = playing_speed(speed);
    if (PLAY_REVERSE) speed = -speed;
    if (!LOOP_SET) {
        loop = 0;
    } else if (!loop) {              // la règle du firmware : elle prend quand la position est dedans
        const i32 frame = (i32)((u32)position >> 6);
        loop = LOOP_IN < frame && frame < LOOP_OUT;
    }
    // La fonction de break travaille sur ses propres mots : on lui prête les nôtres le temps de l'appel.
    const i32 of_break = BREAK_TIME, target = TARGET_SPEED, travel = TRAVEL[0], size = TRAVEL[1];
    const u8 engaged = LOOP_ENGAGED;
    i32 unused[2];
    BREAK_TIME = position;
    TARGET_SPEED = speed;            // son signe choisit le bord où la boucle reprend
    LOOP_ENGAGED = (u8)loop;
    if (!ahead) STOCK_KEEP_TIME(&unused[0], &unused[1], speed, 0);
    ahead = 1;
    STOCK_KEEP_TIME(&unused[0], &unused[1], speed, 0);
    position = BREAK_TIME;
    LOOP_ENGAGED = engaged;
    BREAK_TIME = of_break;
    TARGET_SPEED = target;
    TRAVEL[0] = travel;
    TRAVEL[1] = size;
}

// Une fois par bloc, break tenu : le firmware avance sa position dans le temps et vise l'arrêt. Une flèche tenue, la
// position avance à la vitesse de lecture, et la bande vise celle de la flèche.
void tricks_brake(i32* speed, i32* ramp, i32 target, u32 standing) {
    if (!winding()) {
        STOCK_KEEP_TIME(speed, ramp, target, standing);
        return;
    }
    const i32 wind = TARGET_SPEED;   // 0 aux bouts de la cassette, ou les deux flèches tenues
    i32 play = playing_speed(target);
    if (!FORWARD) play = -play;
    TARGET_SPEED = play;             // son signe choisit le bord où la boucle reprend
    STOCK_KEEP_TIME(speed, ramp, play, 0);
    TARGET_SPEED = wind;
    *speed = wind;
    *ramp = WIND_RAMP;
}

// Une réponse négative est une erreur : le choix par défaut, 0 ici, IN TIME pour S4 BREAK.
static bool is_set(i32 option) { return op1f_option(&op1f_card_tape_tricks, option) == 1; }

void tricks_down(u32 trick) {
    if (held & trick) {              // un relâchement manqué
        held = 0;
        in_time = 0;
    }
    const u32 opposite = shifted & trick;
    const u32 kept = (op1f_option(&op1f_card_tape_tricks, S4_BREAK) != 0 ? BREAK : 0) | (is_set(S5_REVERSE) ? REVERSE : 0) | (is_set(S6_CHOP) ? CHOP : 0);
    const u32 keep = (kept ^ opposite) & trick;
    const bool first = !held;
    held |= trick;                   // d'abord : le pilote audio ne conclut plus
    // `in_time` sans touche tenue : une flèche l'est encore, le temps continue.
    if (first && !in_time) {
        timed = 0;
        // Avec SHIFT+TRICKS, une touche FREE peut être suivie d'une autre IN TIME : le temps compte dès la première.
        if ((kept || is_set(SHIFT_TRICKS)) && (plays() || winding())) {
            position = HEAD;
            loop = LOOP_ENGAGED;
            ahead = 0;
            in_time = 1;
        }
    }
    timed |= keep;
    keeps = (keeps & ~trick) | keep;
    if (trick == BREAK) from_head = !keep && (plays() || winding());
}

// SHIFT + touche, que le firmware ignore : le même appui que sans SHIFT, au réglage opposé. Le relâchement est le même.
void tricks_shift(u32 trick) {
    if (!is_set(SHIFT_TRICKS) || !(plays() || winding())) return;
    shifted = trick;
    if (trick == BREAK) STOCK_BREAK_DOWN();
    else if (trick == REVERSE) STOCK_REVERSE_DOWN();
    else STOCK_CHOP_DOWN();
    shifted = 0;
}

// Reverse ou chop relâché, le firmware ayant fini son propre travail. La dernière touche décide : IN TIME,
// tricks_block reprend au bloc suivant ; FREE, la lecture reste où elle est.
void tricks_up(u32 trick) {
    if (held == trick && !(keeps & trick)) in_time = 0;    // avant `held` : le pilote audio conclurait
    held &= ~trick;
}

// Break relâché : la position où le firmware va sauter.
i32 tricks_break_up() {
    i32 at = BREAK_TIME;
    const bool last = held == BREAK;
    if (from_head) {
        // Un déplacement demandé par l'encodeur attend le bloc suivant.
        at = MOVE_ASKED >= 0 ? MOVE_ASKED << 6 : resume_at(HEAD, LOOP_ENGAGED);
        if (last) in_time = 0;
    } else if (last && in_time && timed) {
        if (plays()) {
            CHOPPING = 0;
            at = resume_at(position, loop);
            in_time = 0;
        } else {
            at = HEAD;               // une flèche est encore tenue : tricks_block reprendra
        }
    } else if (last) {
        in_time = 0;
    }
    from_head = false;
    held &= ~(u32)BREAK;
    return at;
}
