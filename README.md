# tape tricks

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): choose where the tape resumes after the tape tricks, key by key. **By default, everything works as stock.**

| By default: as stock | With the options on |
|---|---|
| ![TAPE TRICKS menu by default: S4 BREAK, S5 REVERSE and S6 CHOP on STOCK](docs/images/menu-default.png) | ![TAPE TRICKS menu with options on: S4 BREAK FREE, S5 REVERSE IN TIME, S6 CHOP IN TIME](docs/images/menu-options-on.png) |

*Captured in the op1emu emulator.*

It was the TAPE TRICKS setting of [tape operations](https://github.com/Reverdy-Carrasco/tape-operations), up to its version 33.

## Settings

SHIFT + COM, then T1, PACKS, TAPE TRICKS. Settings are kept after a restart. They apply when you release number keys 4, 5 and 6 during playback.

| Setting | STOCK (default) | Other choice |
|---|---|---|
| **S4 BREAK** | As stock: in time | **FREE**: where the head is, after its inertia or a move with the blue knob |
| **S5 REVERSE** | As stock: where reverse took the head | **IN TIME** |
| **S6 CHOP** | As stock: near where you pressed, once the current repeat ends | **IN TIME**, at once |

"In time" means where the tape would be if you had not touched it, loop included.

- With reverse or chop on IN TIME, you can also use the arrows (rewind and forward) while holding the key. Once every key is released, the tape resumes in time and at normal speed.
- With several keys held, the setting of the last one released decides. Time counts from the first one pressed.
- If an arrow was pressed first, time counts from where the head is when the trick key goes down.
- STOP while holding a trick cancels the return.
- With the tape stopped, the three keys work as stock, whatever the settings.
- While recording, they work as stock too, unless [out-in](https://github.com/Reverdy-Carrasco/out-in) 4 or later is installed. With it, a take no longer follows the head, and the settings apply.

## Install

The pack needs open-field's base 32 or later (`base.pack`).

1. Do not run it with `tape-operations` 30 to 33: they change the same places of the firmware. Version 34 leaves these keys to this pack.
2. Copy [`out/tape-tricks.pack`](out/tape-tricks.pack) into `user/pk/`.
3. Restart the unit, then choose your settings. The former TAPE TRICKS setting is not carried over.

If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

## State

**Version 2, 27 December 2026. Tested in the [op1emu](https://github.com/atticusmas/op1emu) emulator, not yet on a real OP-1 Field.** Version 1, without the settings while recording, was validated on the unit.

Checked in the emulator:

- IN TIME: no drift against untouched playback, even after 16 tricks in a row, with the arrows, and in reverse playback;
- FREE: break resumes within one frame of the head;
- keys held together, with the same setting or different ones;
- recording with out-in 4: the settings apply, with no drift on IN TIME;
- recording without out-in: the three keys work as stock; STOP during a trick cancels the return;
- default settings: the three keys behave as without the pack;
- running alongside tape operations 34.

Not checked: an external clock, and other packs that change the tape.

## Limits

- IN TIME with a loop: up to 64 frames (1.5 ms) are lost each time the loop wraps while a trick is held. This comes from the firmware's own routine.
- Break on STOCK keeps the stock behaviour with the arrows: rewind or forward during break moves the point where the tape resumes.

## How it works

See [`docs/how-it-works.md`](docs/how-it-works.md).

## Build

In an open-field checkout with the open-xy toolchain, copy `examples/tape-tricks/` into its `examples/`, then:

```bash
python3 -I tools/table_build.py --profile examples/tape-tricks/profile.json --all
python3 -I tools/pack_build.py card \
    --recipe examples/tape-tricks/recipe.json \
    --out examples/tape-tricks/tape-tricks_card.s
python3 -I tools/pack_build.py build3 \
    --recipe examples/tape-tricks/recipe.json \
    --profile examples/tape-tricks/profile.json \
    --out out/tape-tricks.pack
```

Built with open-field commit `c871d99` and open-xy commit `f10f6bd`.

No firmware binary is in this repository.
