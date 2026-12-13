# GBARunner2 Wi-Fi-Link: automatic NiFi pairing patch

This folder contains an experimental patch for the upstream `Gericom/GBARunner2`
`wifi_link` branch. It replaces the manual `masterMac` / `slaveMac` INI pairing
with automatic local discovery.

## Exact patch base

- Repository: https://github.com/Gericom/GBARunner2
- Branch: `wifi_link`
- Base commit: `0b8bbe3a331cee8a23cd292b0716ed7f997fce29`

Apply only to that revision (or verify/rebase it yourself if upstream changes).

## Apply

```sh
git clone https://github.com/Gericom/GBARunner2.git
cd GBARunner2
git checkout 0b8bbe3a331cee8a23cd292b0716ed7f997fce29
git apply --check /path/to/0001-nifi-auto-discovery.patch
git apply /path/to/0001-nifi-auto-discovery.patch
```

The `Validate GBARunner2 NiFi patch` GitHub Actions workflow in this repository
checks that the patch applies cleanly to the pinned upstream commit.

## What changes

- Both consoles send a small broadcast discovery frame.
- A valid peer replies with a unicast acknowledgement.
- The hardware MAC addresses are discovered internally from the DS Wi-Fi firmware.
  They are not typed, copied, or entered by the user.
- The lower MAC address becomes GBA SIO master; the higher becomes slave.
  This deterministic rule makes both consoles choose the same roles.
- The selected peer is used by the existing GBA SIO normal/multiplayer transfer
  code, rather than replacing that serial emulation.
- Discovery beacons continue as a keepalive; a silent peer is dropped and discovery
  restarts.
- The Wi-Fi radio is fixed to channel 10.
- Legacy `masterMac` / `slaveMac` values may remain in an existing INI file, but
  the SIO bridge ignores them. The shared `sio_work_t` fields and ARM9 settings
  code are left untouched to preserve the original shared-memory and VRAM layout.
  Users do not need to add or edit any MAC values.

## Wire format

This patch intentionally keeps the existing GBARunner2 Wi-Fi-Link frame layout:
the SIO command is stored in the third 802.11 address field (`addr3`). Discovery
uses a reserved command byte plus a protocol version and `GBLK` marker. The
standalone 0.4 diagnostic now uses the same `addr3` discovery frame, so it can
check peer discovery against a patched runner. It does not emulate GBA SIO
register transfers or replace the GBARunner2 game runner.

## Important limits

- This is an experimental source patch, not a released GBARunner2 binary.
- The patch changes only ARM7 sources; the ARM9 settings/VRAM layout is left unchanged.
- It has not been tested on the New 3DS + DS Lite hardware combination.
- The deterministic MAC ordering is a transport-level role assignment; actual
  Mario Kart multiplayer must still be tested in-game.
- The 0.4 diagnostic tests the shared discovery frame, but does not exercise the
  GBA SIO data-transfer state machine or prove that a Mario Kart race works.
- No changes are made to upstream `Gericom/GBARunner2`; this patch is stored in
  the `gbam64` project because the connected GitHub account has read-only access
  to the upstream repository.

## Build status

- CI confirms that the patch applies cleanly to the pinned upstream commit.
- The patched ARM7 and ARM9 ELF files compile and link with the current devkitPro
  toolchain.
- The final `.nds` packaging step currently stops at an `ndstool` PHDR 3
  physical-address check. The same check was reproduced on unmodified upstream
  GBARunner2 with only the small RTC compatibility shim applied, so this is a
  pre-existing toolchain/source packaging mismatch, not evidence of a NiFi
  compile failure. No patched GBARunner2 `.nds` binary has been produced yet.

## Test sequence

1. Use the 0.4 SIO-compatible diagnostic on one console and a patched GBARunner2
   build on the other to verify automatic peer discovery.
2. Once the final runner packaging issue is resolved, put the DS build on the
   DS Lite R4 and the 3DS build on the New 3DS SD card.
3. Launch the same GBA ROM on both consoles and enter Mario Kart: Super Circuit's
   Link multiplayer mode.
4. Verify stable SIO exchanges and a complete race before calling the mixed
   hardware setup working.
