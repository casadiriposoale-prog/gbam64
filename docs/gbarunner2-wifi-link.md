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

## Pairing configuration

The upstream settings parser reads `/_gba/gbarunner2.ini`. Its `[link]` section accepts two 12-character hexadecimal MAC addresses with no colons or hyphens:

```ini
[link]
masterMac=001122334455
slaveMac=AABBCCDDEEFF
```

The example values above are placeholders, not real console addresses. Use the actual values displayed by the 0.2 diagnostic on the two consoles. Put the same `masterMac` and `slaveMac` pair in the INI file on both SD cards. The console whose MAC matches `masterMac` becomes the master; the other becomes the slave.

Do not open and save GBARunner2 settings after manually editing the MAC values: the upstream forum instructions warn that the settings screen can overwrite them.

## Test sequence

1. Run the 0.2 diagnostic on each console and record its 12-digit Wi-Fi MAC.
2. Set one address as `masterMac` and the other as `slaveMac` in the same INI file on both consoles.
3. Launch the appropriate prebuilt GBARunner2 Wi-Fi-Link build on each console.
4. Load the exact same USA ROM revision on both.
5. Enter the game's multiplayer Link menu on both consoles. If discovery does not complete, back out and re-enter the multiplayer menu on both consoles a few times, as reported by Gericom.
6. Only claim success after both consoles enter a race and remain synchronized through the finish.

## Scope of this repository

The 0.2 NDS file remains a MAC-address and local-packet diagnostic. It does not contain GBARunner2, does not patch Mario Kart, and is not itself a multiplayer runner. The next development step is to validate the upstream Wi-Fi-Link runner on the mixed hardware, then decide whether a targeted Mario Kart timing/protocol patch is necessary.
