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

The fork's NiFi transmit path constructs this wrapper automatically. The 0.3 diagnostic constructs the same 802.11 + LLC/SNAP framing explicitly and uses the public BlocksDS `Wifi_RawTxFrame` API, which expects the complete 802.11 frame as input.

### GBARunner2 Wi-Fi-Link

The `wifi_link` branch already emulates GBA SIO and sends compact SIO commands/data over raw Wi-Fi frames. However, `arm7/source/sio/sio.cpp` chooses MASTER or SLAVE by comparing the local radio MAC against `masterMac` and `slaveMac` loaded from `/_gba/gbarunner2.ini`.

The aim is to replace this static pairing with a NiFi discovery handshake and an automatically learned peer identity. The SIO state machine and packet timing should be preserved wherever possible.

## 0.3 diagnostic packet format

The 0.3 test broadcasts a compact binary payload after the NiFi LLC/SNAP header:

| Field | Purpose |
|---|---|
| Magic / version | Reject unrelated packets |
| GBA game code | Scope the diagnostic to the USA Mario Kart target |
| Packet type | HELLO or DATA |
| Sender MAC | Internal identity, no manual entry |
| Nonce | Distinguish a peer reboot/session |
| Sequence | Detect packet loss |
| Echo sequence | Observe return-path progress |
| Buttons / frame | Simple live payload |

Both consoles broadcast HELLO until they discover another instance, then exchange DATA packets. This first test checks discovery and packet flow; it does not yet claim serial-transfer compatibility or a working race.

## Latency consideration

The separate jpenny1993/dsnifi project documents a higher-level room protocol with string-encoded lobby packets and timer-driven ACK/retry processing. That can be useful for ordinary multiplayer applications, but the GBA serial bridge should initially use compact raw binary frames to avoid introducing lobby/retry latency into every SIO transfer.

## Compatibility limits

- DS Lite + New 3DS in DS compatibility mode must be tested on hardware.
- The 0.3 app is built using BlocksDS DSWiFi raw-frame APIs, not the old CTurt fork.
- The raw-frame wrapper is based on the CTurt NiFi frame format, but interoperability with every existing NiFi homebrew implementation is not assumed.
- No router or Internet is used.
- The current milestone is discovery and packet exchange only. The next milestone is integrating the discovery result into GBARunner2's ARM7 SIO bridge.
