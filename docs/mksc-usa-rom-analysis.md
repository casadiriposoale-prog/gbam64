# Mario Kart: Super Circuit (USA) ROM analysis

## Verified ROM identity

The uploaded ZIP contained one 4 MiB GBA ROM. The ROM itself was inspected locally; it was not copied into this repository.

| Field | Value |
|---|---|
| Header title | `MARIO KART` |
| Game code | `AMKE` |
| Maker code | `01` |
| ROM version | `0` |
| Size | `4,194,304` bytes |
| SHA-1 | `9d327c030c3e2d9007990518594f70c3340ac56f` |

The SHA-1 matches the expected target in the public `jellees/mksc` decompilation project (`rom.sha1`). This confirms that the uploaded ROM is the exact USA revision targeted by that project.

Reference: https://github.com/jellees/mksc

## Initial multiplayer/serial-code findings

The decompilation contains a relevant assembly module:

- `asm/text0802D708.s`
- `sio2_vblank`
- `sio2_update`
- `sio2_stop`
- `sub_802DCF0`
- `sub_802DF08`
- `sub_802E010`
- `sub_802E0D4`
- `sub_802E2A8`

The code references the GBA serial I/O registers:

| Register | Address |
|---|---:|
| `SIOMULTI0` | `0x04000120` |
| `SIOMULTI1` | `0x04000122` |
| `SIOMULTI2` | `0x04000124` |
| `SIOMULTI3` | `0x04000126` |
| `SIOCNT` | `0x04000128` |
| `SIOMLT_SEND` | `0x0400012A` |
| `RCNT` | `0x04000134` |

The initial disassembly shows a serial communication state machine, VBlank-driven updates, serial IRQ setup/teardown, and reads/writes of the four multiplayer receive registers. This is the right low-level area to study for the original cable-based multiplayer path.

## Next reverse-engineering tasks

1. Trace the callers of the serial setup/update/stop routines to identify the game's multiplayer states.
2. Recover the structures passed into the serial engine and the meaning of the 16-bit words exchanged by each player.
3. Determine whether the game protocol can be reproduced by a compatibility hook in the GBA runtime, rather than rewriting the game logic.
4. Only then design a packet framing and synchronization layer over DSWiFi local multiplayer.

## Important scope note

The ROM is user-supplied copyrighted game data and is intentionally not committed to this repository. This document contains only its identifying hash and technical notes from the public decompilation.
