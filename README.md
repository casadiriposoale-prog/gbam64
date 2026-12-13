# GBA Wireless Link

Experimental local wireless transport and GBA Link Cable research for Nintendo DS-family consoles, with Mario Kart: Super Circuit as the first target.

## Current milestone: 0.4 GBARunner2 SIO-compatible discovery diagnostic

The 0.4 program uses the exact raw 802.11 frame layout used by the GBARunner2 `wifi_link` SIO bridge:

- Raw IEEE 802.11 data frames in promiscuous mode.
- Fixed local channel 10.
- Broadcast discovery packets.
- Automatic peer detection and internal hardware identity.
- No access point, router, Internet connection, or manual MAC entry.

The MAC address is used internally to distinguish the peer from our own frames. The user does not need to look it up, type it, or edit an INI file.

**This is a wireless transport diagnostic, not yet a GBA Link Cable emulator. It does not yet enable Mario Kart multiplayer.**

## Hardware target

- Nintendo DS / DS Lite running the program from an R4 flashcart.
- New Nintendo 3DS running the same `.nds` from TWiLight Menu++ in DS compatibility mode.

## Test

1. Copy `gba_wireless_link_04.nds` to both consoles, or run it on one console and a patched GBARunner2 build on the other.
2. Launch the programs and keep the consoles nearby.
3. Both should automatically discover each other.
4. Confirm that discovery counters increase and the screen reports PEER FOUND.
5. Press A to reset counters, START to exit.

No HOST/JOIN selection and no manual MAC configuration are needed for this discovery test.

## Why this transport

The original GBARunner2 `wifi_link` branch already forwards GBA SIO traffic through raw DS Wi-Fi frames, but it expects fixed `masterMac` and `slaveMac` values in `/_gba/gbarunner2.ini`. This project is testing a broadcast discovery/peer handshake so that those addresses can be learned automatically.

The GBARunner2 patch now sends the same compact broadcast discovery and unicast acknowledgement using the existing SIO-compatible `addr3` frame. It keeps the GBA SIO normal/multiplayer state machine and only replaces the static MAC pairing.

## GBARunner2 automatic NiFi pairing patch

An experimental patch for the upstream `wifi_link` branch is available in
[`patches/GBARunner2-wifi-link`](patches/GBARunner2-wifi-link/README.md).
It removes manual MAC-address setup and discovers the peer automatically.
The patch is not yet hardware-validated; see its README for the exact upstream
base revision, apply instructions, and compatibility limits.

## Mario Kart Super Circuit: next integration milestone

Automatic peer discovery is now implemented as an experimental patch to the GBARunner2 ARM7 SIO bridge. The patch applies cleanly to the pinned upstream revision, and both ARM7 and ARM9 ELF files compile and link.

The remaining build issue is the final `.nds` packaging step: current Linux devkitPro `ndstool` reports a PHDR 3 physical-address mismatch. The same mismatch was reproduced on unmodified upstream GBARunner2 using the same toolchain and only the RTC compatibility shim, so the packaging issue is not specific to the NiFi changes. The patched runner is not yet available as a ready-to-copy `.nds` file.

Next: resolve the upstream/toolchain packaging mismatch, then test automatic discovery on New 3DS + DS Lite and verify a complete Mario Kart race.

The user-provided USA ROM was matched to the public `jellees/mksc` target revision:
- Game code: `AMKE`
- Size: 4,194,304 bytes
- SHA-1: `9d327c030c3e2d9007990518594f70c3340ac56f`

The ROM itself is not stored in this repository.

## References

- [CTurt/dsgmLib NiFi transport example](https://github.com/CTurt/dsgmLib/blob/master/source/DGM_wireless.c)
- [CTurt/dsgmDSWiFi raw NiFi implementation](https://github.com/CTurt/dsgmDSWiFi/blob/master/arm9/source/wifi_arm9.c)
- [BlocksDS DSWiFi raw packet API](https://github.com/blocksds/dswifi/blob/master/include/dswifi9.h)
- [GBARunner2 Wi-Fi-Link branch](https://github.com/Gericom/GBARunner2/tree/wifi_link)
- [GBARunner2 Wi-Fi-Link setup and compatibility notes](https://wiki.gbatemp.net/wiki/GBARunner2/Link)
