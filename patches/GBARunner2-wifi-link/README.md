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
uses a reserved command byte plus a protocol version and `GBLK` marker. It does
**not** use the separate LLC/SNAP payload format from the standalone 0.3
diagnostic app.

## Important limits

- This is an experimental source patch, not a released GBARunner2 binary.
- The patch changes only ARM7 sources; the ARM9 settings/VRAM layout is left unchanged.
- It has not been tested on the New 3DS + DS Lite hardware combination.
- The deterministic MAC ordering is a transport-level role assignment; actual
  Mario Kart multiplayer must still be tested in-game.
- The standalone 0.3 diagnostic currently exercises a different raw-frame layout,
  so its PEER FOUND result alone does not prove that this GBARunner2 patch works.
- No changes are made to upstream `Gericom/GBARunner2`; this patch is stored in
  the `gbam64` project because the connected GitHub account has read-only access
  to the upstream repository.

## Test sequence

1. Apply the patch to the pinned source revision.
2. Build both DS-family runner variants from the patched source.
3. Put the matching build on the DS Lite R4 and New 3DS SD card.
4. Launch the same GBA ROM on both consoles and enable Wi-Fi-Link from the
   in-game GBARunner2 menu.
5. Enter Mario Kart: Super Circuit's Link multiplayer mode on both consoles.
6. Verify peer discovery, stable SIO exchanges, and a complete race before
   calling the mixed-hardware setup working.
