# Mario Kart: Super Circuit wireless-link integration notes

## ROM identity

The user-provided USA ROM was inspected locally and matched the target revision in the public `jellees/mksc` decompilation project:

- Game code: `AMKE`
- Size: 4,194,304 bytes
- SHA-1: `9d327c030c3e2d9007990518594f70c3340ac56f`

The ROM itself is not stored in this repository.

## Existing implementation: GBARunner2 Wi-Fi-Link

The `wifi_link` branch of [Gericom/GBARunner2](https://github.com/Gericom/GBARunner2/tree/wifi_link) already contains the key mechanism that this project was starting to recreate:

- ARM9 emulates the GBA SIO registers and forwards writes to ARM7 over the IPC FIFO.
- ARM7 implements GBA normal and multiplayer serial modes.
- Multiplayer words are exchanged directly between two DS-family Wi-Fi interfaces.
- The pairing configuration is read from `/_gba/gbarunner2.ini`.

The relevant upstream files include:

- `arm9/source/emu/sio.s`
- `arm7/source/sio/sio.cpp`
- `arm7/source/sio/sio_multi.cpp`
- `arm7/source/sio/sio_normal.cpp`
- `arm9/source/settings.vram.cpp`
- `common/sio_work.h`

This makes the upstream runner a much better starting point than writing a new GBA serial emulator inside the standalone diagnostic app.

## Mario Kart evidence and limitations

Gericom reported on GBAtemp on 26 August 2019 that Mario Kart: Super Circuit reached a complete race over Wi-Fi-Link on two DS Lite systems. The same post says the DSi/3DS combination had not been tested. The user target (New 3DS + DS Lite) must therefore be validated on hardware.

The later upstream Wi-Fi-Link release provides these prebuilt files:

- `GBARunner2_arm7dldi_3ds.nds`
- `GBARunner2_arm7dldi_ds.nds`
- `GBARunner2_arm7dldi_dsi.nds`
- `GBARunner2_arm9dldi_ds.nds`

Release: https://github.com/Gericom/GBARunner2/releases/tag/v20200217-194452_0b8bbe3

For the intended setup, start with the 3DS build on the New 3DS through TWiLight Menu++ on SD, and the DS ARM9-DLDI build on the DS Lite R4. If the R4 cannot launch the ARM9-DLDI build, try the ARM7-DLDI DS build. The mixed 3DS/DS configuration is not yet confirmed.

## Automatic NiFi pairing patch

The experimental patch in `patches/GBARunner2-wifi-link/0001-nifi-auto-discovery.patch`
targets the exact upstream `wifi_link` base commit
`0b8bbe3a331cee8a23cd292b0716ed7f997fce29`. It broadcasts a discovery frame,
learns the peer MAC internally, and deterministically assigns master/slave roles.
No user-entered MAC addresses are required. The shared SIO work structure and
ARM9 settings/VRAM code are left unchanged to preserve their layout. Any old
`masterMac` / `slaveMac` values in an INI file are ignored by the patched SIO
bridge; users do not need to add or edit them.

Important protocol distinction: the standalone 0.3 diagnostic uses an IEEE 802.11
header followed by LLC/SNAP and its own payload. The existing GBARunner2
`wifi_link` implementation stores SIO command bytes in the third 802.11 address
field (`addr3`). The integration patch deliberately retains the GBARunner2
`addr3` format. A successful 0.3 diagnostic run therefore does not, by itself,
validate this SIO integration.

The patch is experimental and has not been tested on the mixed New 3DS + DS Lite
setup. It must first apply cleanly to the pinned source and then be built and
tested on hardware.

## Pairing configuration: upstream legacy behavior

The original upstream `wifi_link` build reads `masterMac` and `slaveMac` from `/_gba/gbarunner2.ini`. That is a limitation of the old upstream implementation, not a requirement of NiFi itself.

This project is replacing that manual pairing step with automatic NiFi discovery. The 0.3 diagnostic tests the raw-frame discovery/peer handshake and does not ask the user to enter or copy any MAC address.

The old INI format is documented here only to explain the behavior of the unmodified upstream GBARunner2 build. It is not part of the intended user setup for the automatic-discovery fork.

## Test sequence

1. Run the 0.2 diagnostic on each console and record its 12-digit Wi-Fi MAC.
2. Set one address as `masterMac` and the other as `slaveMac` in the same INI file on both consoles.
3. Launch the appropriate prebuilt GBARunner2 Wi-Fi-Link build on each console.
4. Load the exact same USA ROM revision on both.
5. Enter the game's multiplayer Link menu on both consoles. If discovery does not complete, back out and re-enter the multiplayer menu on both consoles a few times, as reported by Gericom.
6. Only claim success after both consoles enter a race and remain synchronized through the finish.

## Scope of this repository

The 0.2 NDS file remains a MAC-address and local-packet diagnostic. It does not contain GBARunner2, does not patch Mario Kart, and is not itself a multiplayer runner. The next development step is to validate the upstream Wi-Fi-Link runner on the mixed hardware, then decide whether a targeted Mario Kart timing/protocol patch is necessary.
