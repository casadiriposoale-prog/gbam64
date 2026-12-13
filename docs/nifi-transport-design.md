# NiFi transport and GBARunner2 integration design

## Decision

Use the low-level Nintendo DS NiFi raw-frame transport for discovery and GBA SIO data. Do not require the user to enter MAC addresses.

The project has two distinct layers:

1. **NiFi radio/link layer:** DS-mode Wi-Fi, promiscuous receive, raw 802.11 data frames, channel 10, broadcast discovery.
2. **GBA Link emulation layer:** GBA SIO register/state emulation in GBARunner2, carried as compact binary payloads over the NiFi radio layer.

A hardware MAC address remains useful internally to distinguish a peer from the local console and to filter unrelated packets. It is discovered automatically from the radio and is never entered by the user.

## Source findings

### CTurt/dsgmLib

The original NiFi initialization sequence in `source/DGM_wireless.c` is:

- `setWirelessMode(WIRELESS_MODE_NIFI)`
- `Wifi_InitDefault(false)`
- `Wifi_SetPromiscuousMode(1)`
- `Wifi_EnableWifi()`
- `Wifi_RawSetPacketHandler(...)`
- `Wifi_SetChannel(10)`

Its receive callback copies the raw packet and skips the 32-byte combination of 802.11 header and LLC/SNAP header. Its send helper calls `Wifi_RawTxFrame(..., 0x0014, ...)`.

### CTurt/dsgmDSWiFi

Its NiFi mode wraps application payloads in:

- An IEEE 802.11 data frame (frame control `0x0208`).
- Broadcast address fields.
- LLC/SNAP bytes `AA AA 03 00 00 00 08 FE`.
- The application payload.

The fork's NiFi transmit path constructs this wrapper automatically. This LLC/SNAP format is a useful NiFi reference, but it is not the frame layout used by the existing GBARunner2 `wifi_link` SIO bridge.

### GBARunner2 Wi-Fi-Link

The `wifi_link` branch already emulates GBA SIO and sends compact SIO commands/data over raw Wi-Fi frames. However, `arm7/source/sio/sio.cpp` chooses MASTER or SLAVE by comparing the local radio MAC against `masterMac` and `slaveMac` loaded from `/_gba/gbarunner2.ini`.

The aim is to replace this static pairing with a NiFi discovery handshake and an automatically learned peer identity. The SIO state machine and packet timing should be preserved wherever possible.

## GBARunner2-compatible discovery frame (0.4)

The GBARunner2 `wifi_link` branch uses a compact 24-byte 802.11 data header
with the six-byte SIO command stored in `addr3`. The automatic-discovery patch
retains that format rather than switching the serial bridge to LLC/SNAP.

| Field in `addr3` | Purpose |
|---|---|
| Byte 0: `0x7E` | Reserved discovery command |
| Byte 1: version in high nibble, HELLO/ACK flag in low nibble | Protocol version and handshake type |
| Bytes 2-5: `GBLK` | Discovery marker |

The 0.4 standalone diagnostic uses the same frame control (`0x0008`), address
fields, and `addr3` marker. It broadcasts HELLO, replies to HELLO with a unicast
ACK, learns the peer MAC internally, and uses lexicographic MAC ordering to
display the same MASTER/SLAVE role as the patched runner.

After discovery, the patched GBARunner2 continues to use its existing SIO
normal/multiplayer command handling. The 0.4 diagnostic does not emulate those
GBA serial transfers; it only verifies the discovery framing and counts any SIO
frames received from the peer.

## Latency consideration

The separate jpenny1993/dsnifi project documents a higher-level room protocol with string-encoded lobby packets and timer-driven ACK/retry processing. That can be useful for ordinary multiplayer applications, but the GBA serial bridge should initially use compact raw binary frames to avoid introducing lobby/retry latency into every SIO transfer.

## Compatibility limits

- DS Lite + New 3DS in DS compatibility mode must be tested on hardware.
- The 0.4 app is built using BlocksDS DSWiFi raw-frame APIs, not the old CTurt fork.
- The 0.4 discovery frame is specifically matched to the GBARunner2 `wifi_link` branch; it is not assumed to interoperate with all other NiFi homebrew protocols.
- No router or Internet is used.
- The source patch now integrates automatic discovery into the GBARunner2 ARM7 SIO bridge. The remaining milestones are final `.nds` packaging and real-hardware Mario Kart testing.
