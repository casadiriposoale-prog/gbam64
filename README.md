# GBA Wireless Link

Experimental local wireless transport and GBA Link Cable research for Nintendo DS-family consoles, with Mario Kart: Super Circuit as the first target.

## Current milestone: 0.2 MAC finder + transport diagnostic

The current program is a DS-mode diagnostic built with BlocksDS and DSWiFi. It displays the console's Wi-Fi MAC address (12 hexadecimal digits) and tests Host/Client local packet exchange.

**It is not yet a GBA Link Cable emulator and does not itself enable Mario Kart multiplayer.**

## Target hardware

- Nintendo DS / DS Lite running the program from an R4 flashcart.
- New Nintendo 3DS running the same diagnostic from TWiLight Menu++ on the SD card in DS mode.

## Controls

- X: Host, create the local room.
- Y: Join, scan for the matching GBA-WLINK room.
- START: disconnect or exit.

Start HOST on one console, then JOIN on the other. The Host advertises a Nintendo DS local multiplayer access point. No router or Internet is needed.

At the main menu, note the line **WI-FI MAC**. It is printed as 12 hexadecimal characters without separators. Run the program on both consoles and record both addresses.

## Mario Kart Super Circuit: existing Wi-Fi Link research

A pre-existing experimental branch of GBARunner2, `wifi_link`, emulates GBA serial transfers over local DS Wi-Fi. Its source includes multiplayer-mode SIO handling and a `/_gba/gbarunner2.ini` configuration containing `masterMac` and `slaveMac`.

Gericom reported a complete Mario Kart: Super Circuit race over this link on two DS Lite consoles in 2019. The same post explicitly says that DSi/3DS hardware had not been tested. Therefore, the New 3DS + DS Lite combination remains an important hardware test, not a confirmed result.

See [the integration notes](docs/gbarunner2-wifi-link.md) for the prebuilt runner variants and configuration format.

## Build and download

GitHub Actions compiles the diagnostic automatically on every push to `main`.

Open the repository's **Actions** tab, select the latest successful **Build GBA Wireless Link** run, and download the `gba-wireless-link-0.2` artifact. The ZIP contains `gba_wireless_link_02.nds`.

## References

- [GBARunner2 Wi-Fi-Link release](https://github.com/Gericom/GBARunner2/releases/tag/v20200217-194452_0b8bbe3)
- [Gericom's Mario Kart Super Circuit Wi-Fi test report](https://gbatemp.net/threads/gbarunner2.451970/page-94)
- [BlocksDS DSWiFi local multiplayer example](https://github.com/blocksds/sdk/tree/master/examples/dswifi/local_multiplayer)
- [BlocksDS DSWiFi documentation](https://blocksds.skylyrac.net/dswifi/)
