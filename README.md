# GBA Wireless Link

Experimental local wireless transport for Nintendo DS-family consoles, with
Mario Kart: Super Circuit as the intended first GBA game.

## Current milestone: 0.1 diagnostic

The current program is a DS-mode wireless diagnostic built with BlocksDS and
DSWiFi. It tests a Host/Client connection and exchanges small numbered packets.

**It is not yet a GBA Link Cable emulator and does not yet enable Mario Kart
multiplayer.** That requires a separate integration layer for GBA serial
communication and frame synchronization.

## Target hardware

- Nintendo DS / DS Lite running the program from an R4 flashcart.
- New Nintendo 3DS running the same `.nds` from TWiLight Menu++ in DS mode.
- Other DS/3DS models are future compatibility targets.

## Controls

- X: Host, create the local room.
- Y: Join, scan for the matching GBA-WLINK room.
- START: disconnect or exit.

Start HOST on one console, then JOIN on the other. The Host advertises a
Nintendo DS local multiplayer access point. No router or Internet is needed.
This is DS local multiplayer networking (often called Ni-Fi), not standard
Wi-Fi Direct.

## Build and download

GitHub Actions compiles the ROM automatically on every push to `main`.

Open the repository's **Actions** tab, select the latest successful
"Build GBA Wireless Link" run, and download the `gba-wireless-link-0.1`
artifact. The ZIP inside contains `gba_wireless_link_01.nds`.

## Test

1. Copy the same `.nds` to the New 3DS SD card and the R4 microSD.
2. Launch it on both consoles.
3. Press X on one console.
4. Press Y on the other.
5. Check that the Host reports one client and both packet counters increase.

## References

- BlocksDS DSWiFi local multiplayer example:
  https://github.com/blocksds/sdk/tree/master/examples/dswifi/local_multiplayer
- BlocksDS DSWiFi:
  https://github.com/blocksds/dswifi
