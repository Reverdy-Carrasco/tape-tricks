# tape tricks

**Customize the tape tricks: stay in time while playing, or not. Hold SHIFT for the other way. All in a menu, as stock by default.**

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3). The tape tricks are number keys 4 (break), 5 (reverse) and 6 (chop).

| By default | With the other choices |
|---|---|
| ![TAPE TRICKS menu by default: S4 BREAK on IN TIME, S5 REVERSE and S6 CHOP on FREE](docs/images/menu-default.png) | ![TAPE TRICKS menu with options on: S4 BREAK FREE, S5 REVERSE IN TIME, S6 CHOP IN TIME, SHIFT+TRICKS ON](docs/images/menu-options-on.png) |

*Captured in the op1emu emulator.*

It was the TAPE TRICKS setting of [tape operations](https://github.com/Reverdy-Carrasco/tape-operations), up to its version 33.

## Settings

SHIFT + COM, then T1, PACKS, TAPE TRICKS. Settings are kept after a restart. They apply when you release number keys 4, 5 and 6 during playback.

| Setting | Default | Other choice |
|---|---|---|
| **S4 BREAK** | **IN TIME**, as stock, and the arrows no longer break the timing | **FREE**: where the head is, after its inertia, the blue knob or an arrow |
| **S5 REVERSE** | **FREE**, as stock: where reverse took the head | **IN TIME** |
| **S6 CHOP** | **FREE**, as stock: near where you pressed, once the current repeat ends | **IN TIME**, at once |
| **SHIFT+TRICKS** | OFF, as stock: SHIFT with these keys does nothing | **ON**: SHIFT + 4, 5 or 6 does the trick with the other choice of its setting. |

"In time" means where the tape would be if you had not touched it, loop included.

- You can use the arrows (rewind and forward) while holding a trick, whatever its setting. During break, an arrow moves the tape while you hold it, then break stops the tape again. On IN TIME, once every key is released, the tape resumes in time and at normal speed.
- SHIFT counts when the key goes down: you can release it at once. It works while the tape plays, on the tape and mixer screens.
- With several keys held, the setting of the last one released decides. Time counts from the first one pressed.
- If an arrow was pressed first, time counts from where the head is when the trick key goes down.
- STOP while holding a trick cancels the return.
- With the tape stopped, the three keys work as stock, whatever the settings.
- While recording, they work as stock too, unless [out-in](https://github.com/Reverdy-Carrasco/out-in) 4 or later is installed. With it, a take no longer follows the head, and the settings apply.

## Install

The pack needs open-field's base 32 or later (`base.pack`).

1. Do not run it with `tape-operations` 30 to 33: they change the same places of the firmware. Version 34 leaves these keys to this pack.
2. Copy [`out/tape-tricks.pack`](out/tape-tricks.pack) into `user/pk/`.
3. Restart the unit, then choose your settings. The former TAPE TRICKS setting is not carried over. Coming from version 3 or earlier, check S4 BREAK: its two choices changed places.

If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

## State

**Version 6, 31 December 2026. Tested on a real OP-1 Field**, and in the [op1emu](https://github.com/atticusmas/op1emu) emulator.

Checked in the emulator:

- IN TIME: no drift against untouched playback, even after 16 tricks in a row, with the arrows, and in reverse playback;
- FREE: break resumes within one frame of the head;
- keys held together, with the same setting or different ones;
- recording with out-in 4: the settings apply, with no drift on IN TIME;
- recording without out-in: the three keys work as stock; STOP during a trick cancels the return;
- default settings: reverse and chop behave as without the pack, and so does break without the arrows;
- SHIFT+TRICKS: SHIFT gives the same result as the other setting, on each key; with it off, SHIFT does nothing;
- running alongside tape operations, out-in and 8 tracks.

Not checked: an external clock, and other packs that change the tape.

## Limits

- IN TIME with a loop: up to 64 frames (1.5 ms) are lost each time the loop wraps while a trick is held. This comes from the firmware's own routine.
- STOP while an arrow is held: the tape plays again when you release the arrow, as stock.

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

Built with open-field commit `c871d99`, tested with the base of commit `16a1918`, and open-xy commit `f10f6bd`.

No firmware binary is in this repository.

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field).
