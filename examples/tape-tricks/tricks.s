/* tape tricks : les stubs. Les sept premiers remplacent 8 octets qui commencent et finissent
 * sur une limite d'instruction, et refont ce qu'ils remplacent. Les trois derniers sont dans les tables des touches
 * pressees avec SHIFT.
 */
.text
.align 2

/* 0x11a08110, CALL.a 0x8f01fc50 (la vitesse du bloc), dans le pilote audio de la cassette. */
.global op1f_tt_block
.type op1f_tt_block, STT_FUNC
op1f_tt_block:
    [--SP] = RETS;
    SP += -12;
    P1.H = 0x8f01;
    P1.L = 0xfc50;
    CALL (P1);
    SP += 12;
    [--SP] = R0;
    SP += -12;
    CALL op1f_tricks_block;
    SP += 12;
    R0 = [SP++];
    RETS = [SP++];
    RTS;
.size op1f_tt_block, .-op1f_tt_block

/* 0x8c0c1b0c : [0x11905a48] = R0 (break enfoncé). */
.global op1f_tt_break_down
.type op1f_tt_break_down, STT_FUNC
op1f_tt_break_down:
    P1.H = 0x1190;
    P1.L = 0x5a48;
    [P1] = R0;
    [--SP] = RETS;
    SP += -12;
    R0 = 1;
    CALL op1f_tricks_down;
    SP += 12;
    RETS = [SP++];
    RTS;
.size op1f_tt_break_down, .-op1f_tt_break_down

/* 0x8c0c1fe0 : R0 = [0x11905a48] (break relâché). */
.global op1f_tt_break_up
.type op1f_tt_break_up, STT_FUNC
op1f_tt_break_up:
    [--SP] = RETS;
    SP += -12;
    CALL op1f_tricks_break_up;
    SP += 12;
    RETS = [SP++];
    RTS;
.size op1f_tt_break_up, .-op1f_tt_break_up

/* 0x8c0c3a18 : R1 = [0x11905a04] (reverse enfoncé). */
.global op1f_tt_reverse_down
.type op1f_tt_reverse_down, STT_FUNC
op1f_tt_reverse_down:
    [--SP] = RETS;
    SP += -12;
    R0 = 2;
    CALL op1f_tricks_down;
    SP += 12;
    RETS = [SP++];
    P1.H = 0x1190;
    P1.L = 0x5a04;
    R1 = [P1];
    RTS;
.size op1f_tt_reverse_down, .-op1f_tt_reverse_down

/* 0x8c0c3ab4 (reverse relâché). La fin de la fonction du firmware est dans la place : on la termine ici. */
.global op1f_tt_reverse_up
.type op1f_tt_reverse_up, STT_FUNC
op1f_tt_reverse_up:
    P1.H = 0x8c0c;
    P1.L = 0x3888;
    CALL (P1);
    R0 = 2;
    CALL op1f_tricks_up;
    UNLINK;
    RTS;
.size op1f_tt_reverse_up, .-op1f_tt_reverse_up

/* 0x8c0c201a : B[0x11905a55] = R6 (chop enfoncé). */
.global op1f_tt_chop_down
.type op1f_tt_chop_down, STT_FUNC
op1f_tt_chop_down:
    [--SP] = RETS;
    SP += -12;
    R0 = 4;
    CALL op1f_tricks_down;
    SP += 12;
    RETS = [SP++];
    P1.H = 0x1190;
    P1.L = 0x5a55;
    B[P1] = R6;
    RTS;
.size op1f_tt_chop_down, .-op1f_tt_chop_down

/* 0x8c0c1ada : B[0x11905a55] = R0 (chop relâché). */
.global op1f_tt_chop_up
.type op1f_tt_chop_up, STT_FUNC
op1f_tt_chop_up:
    P1.H = 0x1190;
    P1.L = 0x5a55;
    B[P1] = R0;
    [--SP] = RETS;
    SP += -12;
    R0 = 4;
    CALL op1f_tricks_up;
    SP += 12;
    RETS = [SP++];
    RTS;
.size op1f_tt_chop_up, .-op1f_tt_chop_up

/* SHIFT + break, cassette et mixeur. On arrive par un saut, juste apres le LINK du firmware (12 octets au moins pour
 * les arguments), sans registre empile : la fin est la sienne, qui repond 1. */
.global op1f_tt_shift_break
.type op1f_tt_shift_break, STT_FUNC
op1f_tt_shift_break:
    R0 = 1;
    CALL op1f_tricks_shift;
    UNLINK;
    R0 = 1;
    RTS;
.size op1f_tt_shift_break, .-op1f_tt_shift_break

/* SHIFT + reverse, cassette et mixeur. On arrive par un saut, juste apres le LINK du firmware (12 octets au moins pour
 * les arguments), sans registre empile : la fin est la sienne, qui repond 1. */
.global op1f_tt_shift_reverse
.type op1f_tt_shift_reverse, STT_FUNC
op1f_tt_shift_reverse:
    R0 = 2;
    CALL op1f_tricks_shift;
    UNLINK;
    R0 = 1;
    RTS;
.size op1f_tt_shift_reverse, .-op1f_tt_shift_reverse

/* SHIFT + chop, cassette et mixeur. On arrive par un saut, juste apres le LINK du firmware (12 octets au moins pour
 * les arguments), sans registre empile : la fin est la sienne, qui repond 1. */
.global op1f_tt_shift_chop
.type op1f_tt_shift_chop, STT_FUNC
op1f_tt_shift_chop:
    R0 = 4;
    CALL op1f_tricks_shift;
    UNLINK;
    R0 = 1;
    RTS;
.size op1f_tt_shift_chop, .-op1f_tt_shift_chop
