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

1. Copy the same `gba_wireless_link_04.nds` to both consoles.
2. Launch it on both consoles.
3. Keep the consoles nearby.
4. Both should automatically discover each other.
5. Confirm that TX and RX counters increase on both screens.
6. Press A to reset counters, START to exit.

No HOST/JOIN selection and no manual MAC configuration are needed for this discovery test.

## Why this transport

The original GBARunner2 `wifi_link` branch already forwards GBA SIO traffic through raw DS Wi-Fi frames, but it expects fixed `masterMac` and `slaveMac` values in `/_gba/gbarunner2.ini`. This project is testing a broadcast discovery/peer handshake so that those addresses can be learned automatically.

The low-level raw-frame approach is preferred for GBA SIO traffic. High-level lobby protocols with timer-driven acknowledgement/retry queues are useful for ordinary game state, but may add unnecessary latency to emulated serial transfers.

## GBARunner2 automatic NiFi pairing patch

An experimental patch for the upstream `wifi_link` branch is available in
[`patches/GBARunner2-wifi-link`](patches/GBARunner2-wifi-link/README.md).
It removes manual MAC-address setup and discovers the peer automatically.
The patch is not yet hardware-validated; see its README for the exact upstream
base revision, apply instructions, and compatibility limits.

## Mario Kart Super Circuit: next integration milestone

After the mixed DS Lite + New 3DS transport test passes, the next task is to port automatic peer discovery into the GBARunner2 SIO bridge, replace static MAC configuration, and preserve the GBA multiplayer transfer timing/state machine.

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
