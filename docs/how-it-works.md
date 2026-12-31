# How it works

The pack changes fourteen places of the firmware: eight of eight bytes in the code, and six words in tables. The loader checks each place before changing it. Addresses are for the stock `os.ldr` 1.7.3, SHA-256 `d134eb1ac7ad88e8370d988329cd5d7419f016005b1d269034f9cf7166fad0ec`.

Source: `tricks.cpp`, `tricks.s`.

| Address | What the pack does there |
|---|---|
| `0x11a08110` | In the tape's audio driver, once per block: moves the in-time position, and resumes |
| `0x11a08332` | The same driver, while break is held: the call that moves the in-time position and brakes the tape |
| `0x8c0c1b0c`, `0x8c0c1fe0` | Break pressed, break released |
| `0x8c0c3a18`, `0x8c0c3ab4` | Reverse pressed, reverse released |
| `0x8c0c201a`, `0x8c0c1ada` | Chop pressed, chop released |
| `0x8401063c`, `0x84010640`, `0x84010644` | Tape screen, keys pressed with SHIFT: 4, 5 and 6 |
| `0x8400f794`, `0x8400f798`, `0x8400f79c` | Mixer screen, the same |

On a stock unit, only break is in time. When it goes down, the firmware copies the head's position to `0x11905a48`. The audio driver then moves that copy at playback speed with `0x8f020208`, which also handles the loop. On release, the tape jumps there. Reverse and chop have no such position.

IN TIME, break included, keeps a position of its own and moves it with the same firmware routine.

- **One block ahead.** Every jump waits one block of 64 frames for a short fade. Stock break loses that block each time; the pack's position runs one block ahead to make up for it.
- **Arrows.** Rewind and forward change the transport (`0x11905a04`) from 2 to 3. The pack then asks the firmware what the playback speed would be, so the position keeps its pace.
- **No momentum on resume.** An arrow leaves the tape running fast. The pack sets `0x11905a4c`, the firmware's own flag to take the target speed at once.
- **Several keys.** If a trick is on IN TIME, the position starts with the first key pressed, whichever it is. The last key released decides: on IN TIME the tape goes to that position, on FREE it stays where the firmware left it, or, for break, where the head is.

SHIFT + 4, 5 or 6 does nothing on a stock unit: six table entries lead to an empty answer. With SHIFT+TRICKS on, they call the firmware's own key-down functions, with the setting reversed for that press.

**Arrows during break.** While break is held, the driver aims at speed 0 whatever the arrows ask, and moves the in-time position at the arrow's speed. The pack aims at the arrow's speed while it is held, and keeps the position at playback speed.

FREE gives break the head's current position instead of the in-time one.

During a recording, the pack stays out of the way unless out-in offers the name `op1f_out_in_heads_1`: without it, the recording would follow every jump of the head.
