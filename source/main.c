// SPDX-License-Identifier: MIT
// GBA Wireless Link 0.4 - GBARunner2 SIO-compatible NiFi discovery test.
//
// This uses the exact compact raw-frame layout used by the GBARunner2
// wifi_link branch: an 802.11 data header with the six-byte command/magic
// stored in addr3. It can discover another copy of this test or a patched
// GBARunner2 instance without manual MAC configuration.
//
// This is still a discovery/transport diagnostic, not a GBA Link Cable
// emulator. It does not itself launch or enable Mario Kart multiplayer.

#include <nds.h>
#include <dswifi9.h>
#include <stdio.h>
#include <string.h>

#define GWL_VERSION          1
#define GWL_DISCOVERY_CMD    0x7E
#define GWL_DISCOVERY_HELLO  1
#define GWL_DISCOVERY_ACK    2
#define GWL_MAGIC0           0x4247u /* "GB" in little-endian word */
#define GWL_MAGIC1           0x4B4Cu /* "LK" in little-endian word */
#define GWL_CHANNEL          10
#define GWL_RATE             WIFI_TRANSFER_RATE_2MBPS
#define GWL_DISCOVERY_FRAMES 15
#define GWL_KEEPALIVE_FRAMES 60
#define GWL_PEER_TIMEOUT     180

typedef struct __attribute__((packed, aligned(4))) {
    u16 frame_control;
    u16 duration;
    u8 addr1[6];
    u8 addr2[6];
    u8 addr3[6];
    u16 sequence_control;
} GwlRawFrame;

static PrintConsole topScreen;
static PrintConsole bottomScreen;

static u8 localMac[6];
static u8 peerMac[6];
static volatile bool peerKnown;
static volatile u32 frameCounter;
static volatile u32 lastPeerSeenFrame;
static volatile u32 txPackets;
static volatile u32 rxDiscoveryPackets;
static volatile u32 rxSioPackets;
static volatile u32 invalidPackets;
static volatile u32 txErrors;
static volatile u8 lastSioCommand;
static volatile bool ackPending;
static u8 ackDestination[6];
static u16 ieeeSequence;
static volatile bool isMaster;

static bool MacEqual(const u8 *a, const u8 *b)
{
    return memcmp(a, b, 6) == 0;
}

static void SendDiscoveryPacket(const u8 *destination, u8 flag)
{
    GwlRawFrame frame;
    memset(&frame, 0, sizeof(frame));

    // GBARunner2 wifi_link uses a plain 802.11 data frame (FC 0x0008)
    // and carries its six-byte SIO command in addr3.
    frame.frame_control = 0x0008;
    memcpy(frame.addr1, destination, 6);
    memcpy(frame.addr2, localMac, 6);
    frame.addr3[0] = GWL_DISCOVERY_CMD;
    frame.addr3[1] = (GWL_VERSION << 4) | (flag & 0x0F);
    frame.addr3[2] = 'G';
    frame.addr3[3] = 'B';
    frame.addr3[4] = 'L';
    frame.addr3[5] = 'K';
    frame.sequence_control = (ieeeSequence++ & 0x0FFF) << 4;

    if (Wifi_RawTxFrame(sizeof(frame), GWL_RATE, (const void *)&frame) == 0)
        txPackets++;
    else
        txErrors++;
}

static bool PairWithPeer(const u8 *source)
{
    if (MacEqual(source, localMac))
        return false;

    if (peerKnown)
        return MacEqual(source, peerMac);

    memcpy(peerMac, source, sizeof(peerMac));
    peerKnown = true;

    // Match the patched GBARunner2 role rule on both consoles.
    isMaster = memcmp(localMac, peerMac, sizeof(localMac)) < 0;
    lastPeerSeenFrame = frameCounter;
    return true;
}

static void HandleDiscoveryPacket(const GwlRawFrame *frame)
{
    u8 versionFlags = frame->addr3[1];
    u8 version = versionFlags >> 4;
    u8 flag = versionFlags & 0x0F;

    if (version != GWL_VERSION ||
        (flag != GWL_DISCOVERY_HELLO && flag != GWL_DISCOVERY_ACK))
        return;

    if (!PairWithPeer(frame->addr2))
        return;

    lastPeerSeenFrame = frameCounter;
    rxDiscoveryPackets++;

    if (flag == GWL_DISCOVERY_HELLO) {
        memcpy(ackDestination, frame->addr2, sizeof(ackDestination));
        ackPending = true;
    }
}

static void RawPacketHandler(int packetID, int packetLength)
{
    GwlRawFrame frame;

    if (packetLength < (int)sizeof(frame)) {
        invalidPackets++;
        return;
    }

    Wifi_RxRawReadPacket(packetID, sizeof(frame), (u16 *)&frame);

    if (frame.addr3[0] == GWL_DISCOVERY_CMD &&
        frame.addr3[2] == 'G' &&
        frame.addr3[3] == 'B' &&
        frame.addr3[4] == 'L' &&
        frame.addr3[5] == 'K') {
        HandleDiscoveryPacket(&frame);
        return;
    }

    if (peerKnown && MacEqual(frame.addr2, peerMac)) {
        lastPeerSeenFrame = frameCounter;
        rxSioPackets++;
        lastSioCommand = frame.addr3[0];
    }
}

static void ProcessPendingAck(void)
{
    u8 destination[6];
    bool sendAck = false;
    int oldIme = enterCriticalSection();

    if (ackPending) {
        memcpy(destination, ackDestination, sizeof(destination));
        ackPending = false;
        sendAck = true;
    }

    leaveCriticalSection(oldIme);

    if (sendAck)
        SendDiscoveryPacket(destination, GWL_DISCOVERY_ACK);
}

static void ResetPeer(void)
{
    int oldIme = enterCriticalSection();
    peerKnown = false;
    ackPending = false;
    memset(peerMac, 0, sizeof(peerMac));
    lastPeerSeenFrame = frameCounter;
    isMaster = false;
    leaveCriticalSection(oldIme);
}

static void ResetCounters(void)
{
    txPackets = 0;
    rxDiscoveryPackets = 0;
    rxSioPackets = 0;
    invalidPackets = 0;
    txErrors = 0;
    lastSioCommand = 0;
}

static void DrawScreen(void)
{
    consoleSelect(&topScreen);
    consoleClear();
    printf("GBA WIRELESS LINK 0.4\n");
    printf("GBARUNNER2 SIO NIFI\n");
    printf("----------------------\n");
    printf("Channel: %d  Rate: 2 Mbps\n", GWL_CHANNEL);
    printf("Frame: 802.11 FC 0008\n");
    printf("Discovery: addr3 / GBLK\n");
    printf("MAC setup: AUTOMATIC\n");

    consoleSelect(&bottomScreen);
    consoleClear();
    printf("Status: %s\n\n", peerKnown ? "PEER FOUND" : "SEARCHING");
    if (peerKnown) {
        printf("Role: %s\n", isMaster ? "MASTER" : "SLAVE");
        printf("Peer MAC: **:**:**:**:%02X:%02X\n",
               peerMac[4], peerMac[5]);
    } else {
        printf("Waiting for another console...\n");
        printf("Run this test or patched GBARunner2\n");
        printf("on the other DS-family console.\n");
    }

    printf("\nTX discovery: %lu\n", (unsigned long)txPackets);
    printf("RX discovery: %lu\n", (unsigned long)rxDiscoveryPackets);
    printf("RX SIO frames: %lu\n", (unsigned long)rxSioPackets);
    printf("Last SIO command: %02X\n", lastSioCommand);
    printf("Invalid frames: %lu\n", (unsigned long)invalidPackets);
    printf("TX errors: %lu\n", (unsigned long)txErrors);
    printf("\nA: reset counters  START: exit\n");
    printf("No router. No manual MAC entry.\n");
}

int main(void)
{
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(&topScreen, 0, BgType_Text4bpp, BgSize_T_256x256,
                31, 0, true, true);
    consoleInit(&bottomScreen, 0, BgType_Text4bpp, BgSize_T_256x256,
                31, 3, false, true);

    consoleSelect(&topScreen);
    consoleClear();
    printf("Initializing SIO-compatible NiFi...\n");

    if (!Wifi_InitDefault(INIT_ONLY | WIFI_LOCAL_ONLY)) {
        consoleClear();
        printf("DSWiFi initialization failed.\n");
        while (1) {
            swiWaitForVBlank();
            scanKeys();
            if (keysDown() & KEY_START)
                return 1;
        }
    }

    int macBytes = Wifi_GetData(WIFIGETDATA_MACADDRESS,
                                sizeof(localMac), localMac);
    if (macBytes < (int)sizeof(localMac)) {
        consoleClear();
        printf("Could not read Wi-Fi hardware ID.\n");
        while (1) {
            swiWaitForVBlank();
            scanKeys();
            if (keysDown() & KEY_START)
                break;
        }
        Wifi_Deinit();
        return 1;
    }

    Wifi_SetPromiscuousMode(1);
    Wifi_RawSetPacketHandler(RawPacketHandler);
    Wifi_EnableWifi();
    Wifi_SetChannel(GWL_CHANNEL);

    for (int i = 0; i < 6; i++)
        swiWaitForVBlank();

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        frameCounter++;
        ProcessPendingAck();

        if (peerKnown &&
            frameCounter - lastPeerSeenFrame > GWL_PEER_TIMEOUT)
            ResetPeer();

        u32 interval = peerKnown ? GWL_KEEPALIVE_FRAMES : GWL_DISCOVERY_FRAMES;
        if ((frameCounter % interval) == 0) {
            static const u8 broadcastMac[6] = {
                0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
            };
            SendDiscoveryPacket(broadcastMac, GWL_DISCOVERY_HELLO);
        }

        if (keysDown() & KEY_A)
            ResetCounters();

        if ((frameCounter & 3) == 0)
            DrawScreen();

        if (keysDown() & KEY_START)
            break;
    }

    Wifi_RawSetPacketHandler(NULL);
    Wifi_DisableWifi();
    Wifi_Deinit();
    return 0;
}
