// SPDX-License-Identifier: MIT
// GBA Wireless Link 0.3 - NiFi raw-frame discovery diagnostic.
//
// Uses the DS NiFi approach: raw 802.11 frames, promiscuous receive,
// fixed local channel, no access point and no manual MAC configuration.
// The MAC is carried internally as a peer identity; the user never enters it.
//
// This is a transport diagnostic. It does NOT yet emulate the GBA Link Cable
// registers or enable Mario Kart multiplayer.

#include <nds.h>
#include <dswifi9.h>
#include <stdio.h>
#include <string.h>

#define GWL_VERSION          1
#define GWL_MAGIC            0x314C5747u /* "GWL1" in little-endian memory */
#define GWL_GAME_CODE        0x454B4D41u /* "AMKE" - Mario Kart Super Circuit USA */
#define NIFI_CHANNEL         10
#define NIFI_RATE            WIFI_TRANSFER_RATE_2MBPS
#define RX_QUEUE_SIZE        16
#define RX_QUEUE_MASK        (RX_QUEUE_SIZE - 1)
#define NIFI_HEADER_SIZE     32

enum NifiPacketType {
    NIFI_PACKET_HELLO = 1,
    NIFI_PACKET_DATA  = 2
};

typedef struct __attribute__((packed)) {
    u16 frame_control;
    u16 duration;
    u8 addr1[6];
    u8 addr2[6];
    u8 addr3[6];
    u16 sequence_control;
} Ieee80211Header;

typedef struct __attribute__((packed)) {
    u8 dsap;
    u8 ssap;
    u8 control;
    u8 oui[3];
    u16 protocol;
} LlcSnapHeader;

typedef struct __attribute__((packed)) {
    u32 magic;
    u32 game_code;
    u8 version;
    u8 packet_type;
    u16 flags;
    u8 sender_mac[6];
    u16 reserved;
    u32 nonce;
    u32 sequence;
    u32 echo_sequence;
    u16 buttons;
    u16 frame;
} NifiPayload;

typedef struct __attribute__((packed, aligned(4))) {
    Ieee80211Header ieee;
    LlcSnapHeader llc;
    NifiPayload payload;
} NifiFrame;

static PrintConsole topScreen;
static PrintConsole bottomScreen;

static u8 localMac[6];
static u8 peerMac[6];
static u32 localNonce;
static u32 peerNonce;
static bool peerKnown;
static u32 frameCounter;
static u32 txSequence;
static u32 lastPeerSequence;
static u32 peerLastSeenFrame;
static u32 txPackets;
static u32 rxPackets;
static u32 lostPackets;
static u32 invalidPackets;
static u32 txErrors;
static u32 rxQueueOverflows;
static u16 peerButtons;
static u32 peerEchoSequence;
static u16 ieeeSequence;

static NifiPayload rxQueue[RX_QUEUE_SIZE];
static volatile u8 rxWriteIndex;
static volatile u8 rxReadIndex;
static volatile u32 rxOverflowCount;

static const u8 llcBytes[8] = {
    0xAA, 0xAA, 0x03, 0x00, 0x00, 0x00, 0x08, 0xFE
};

static bool MacEqual(const u8 *a, const u8 *b)
{
    return memcmp(a, b, 6) == 0;
}

static u32 MakeNonce(const u8 *mac)
{
    u32 value = 0xA5C39E71u;
    for (int i = 0; i < 6; i++)
        value = (value << 5) ^ (value >> 27) ^ mac[i];
    return value ? value : 1;
}

static void RawPacketHandler(int address, int length)
{
    u8 buffer[128] __attribute__((aligned(4)));
    NifiPayload packet;

    if (length < NIFI_HEADER_SIZE + (int)sizeof(packet) ||
        length > (int)sizeof(buffer)) {
        invalidPackets++;
        return;
    }

    Wifi_RxRawReadPacket((u32)address, (u32)length, buffer);

    if (memcmp(buffer + 24, llcBytes, sizeof(llcBytes)) != 0) {
        return;
    }

    memcpy(&packet, buffer + NIFI_HEADER_SIZE, sizeof(packet));

    if (packet.magic != GWL_MAGIC ||
        packet.game_code != GWL_GAME_CODE ||
        packet.version != GWL_VERSION) {
        return;
    }

    if (MacEqual(packet.sender_mac, localMac))
        return;

    u8 next = (rxWriteIndex + 1) & RX_QUEUE_MASK;
    if (next == rxReadIndex) {
        rxOverflowCount++;
        return;
    }

    memcpy(&rxQueue[rxWriteIndex], &packet, sizeof(packet));
    rxWriteIndex = next;
}

static bool PopReceivedPacket(NifiPayload *packet)
{
    bool available = false;
    int oldIme = enterCriticalSection();

    if (rxReadIndex != rxWriteIndex) {
        memcpy(packet, &rxQueue[rxReadIndex], sizeof(*packet));
        rxReadIndex = (rxReadIndex + 1) & RX_QUEUE_MASK;
        available = true;
    }

    leaveCriticalSection(oldIme);
    return available;
}

static void ProcessReceivedPackets(void)
{
    NifiPayload packet;

    while (PopReceivedPacket(&packet)) {
        if (peerKnown && !MacEqual(packet.sender_mac, peerMac))
            continue;

        if (!peerKnown) {
            memcpy(peerMac, packet.sender_mac, sizeof(peerMac));
            peerNonce = packet.nonce;
            peerKnown = true;
            lastPeerSequence = packet.sequence;
            peerLastSeenFrame = frameCounter;
        } else if (packet.nonce != peerNonce) {
            // The peer restarted. Keep the same peer identity and reset sequence tracking.
            peerNonce = packet.nonce;
            lastPeerSequence = packet.sequence;
            lostPackets = 0;
        }

        peerLastSeenFrame = frameCounter;

        if (packet.packet_type == NIFI_PACKET_DATA) {
            if (packet.sequence > lastPeerSequence + 1)
                lostPackets += packet.sequence - lastPeerSequence - 1;

            if (packet.sequence > lastPeerSequence)
                lastPeerSequence = packet.sequence;

            peerButtons = packet.buttons;
            peerEchoSequence = packet.echo_sequence;
            rxPackets++;
        }
    }

    if (peerKnown && frameCounter - peerLastSeenFrame > 180) {
        peerKnown = false;
        memset(peerMac, 0, sizeof(peerMac));
        peerNonce = 0;
        lastPeerSequence = 0;
        peerButtons = 0;
        peerEchoSequence = 0;
    }

    rxQueueOverflows = rxOverflowCount;
}

static int SendNifiPacket(u8 packetType, u16 buttons)
{
    NifiFrame frame;
    memset(&frame, 0, sizeof(frame));

    // Match the classic DS NiFi raw-data framing: 802.11 data frame,
    // broadcast addresses, followed by LLC/SNAP protocol 0x08FE.
    frame.ieee.frame_control = 0x0208;
    frame.ieee.duration = 0;
    memset(frame.ieee.addr1, 0xFF, 6);
    memset(frame.ieee.addr2, 0xFF, 6);
    memset(frame.ieee.addr3, 0xFF, 6);
    frame.ieee.sequence_control = (ieeeSequence++ & 0x0FFF) << 4;

    memcpy(&frame.llc, llcBytes, sizeof(llcBytes));

    frame.payload.magic = GWL_MAGIC;
    frame.payload.game_code = GWL_GAME_CODE;
    frame.payload.version = GWL_VERSION;
    frame.payload.packet_type = packetType;
    memcpy(frame.payload.sender_mac, localMac, sizeof(localMac));
    frame.payload.nonce = localNonce;
    frame.payload.sequence = ++txSequence;
    frame.payload.echo_sequence = lastPeerSequence;
    frame.payload.buttons = buttons;
    frame.payload.frame = (u16)frameCounter;

    int result = Wifi_RawTxFrame(sizeof(frame), NIFI_RATE, &frame);
    if (result == 0)
        txPackets++;
    else
        txErrors++;

    return result;
}

static void DrawScreen(void)
{
    consoleSelect(&topScreen);
    consoleClear();
    printf("GBA WIRELESS LINK 0.3\n");
    printf("NIFI DIRECT DISCOVERY\n");
    printf("----------------------\n");
    printf("Channel: %d  Rate: 2 Mbps\n", NIFI_CHANNEL);
    printf("Game: MARIO KART USA\n");
    printf("MAC setup: AUTOMATIC\n");

    consoleSelect(&bottomScreen);
    consoleClear();
    printf("Status: %s\n\n", peerKnown ? "PEER FOUND" : "SEARCHING");
    if (peerKnown) {
        printf("Peer ID: **:**:**:**:%02X:%02X\n",
               peerMac[4], peerMac[5]);
        printf("Peer nonce: %08lX\n", (unsigned long)peerNonce);
    } else {
        printf("Waiting for another console...\n");
        printf("Start this same app on both DS systems.\n");
    }

    printf("\nTX packets: %lu\n", (unsigned long)txPackets);
    printf("RX packets: %lu\n", (unsigned long)rxPackets);
    printf("Lost sequence: %lu\n", (unsigned long)lostPackets);
    printf("TX errors: %lu\n", (unsigned long)txErrors);
    printf("Invalid frames: %lu\n", (unsigned long)invalidPackets);
    printf("RX queue overflow: %lu\n", (unsigned long)rxQueueOverflows);
    printf("Peer buttons: %04X\n", peerButtons);
    printf("Peer echo: %lu\n", (unsigned long)peerEchoSequence);
    printf("\nA: reset counters   START: exit\n");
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
    consoleArm7Setup(&topScreen, 1024);
    printf("Initializing DS NiFi raw wireless...\n");

    // Force DS compatibility mode even on DSi/3DS hardware.
    if (!Wifi_InitDefault(INIT_ONLY | WIFI_LOCAL_ONLY)) {
        printf("DSWiFi initialization failed.\n");
        while (1) {
            swiWaitForVBlank();
            scanKeys();
            if (keysDown() & KEY_START)
                return 1;
        }
    }

    Wifi_SetPromiscuousMode(1);
    Wifi_RawSetPacketHandler(RawPacketHandler);
    Wifi_EnableWifi();
    Wifi_SetChannel(NIFI_CHANNEL);

    for (int i = 0; i < 6; i++)
        swiWaitForVBlank();

    int macBytes = Wifi_GetData(WIFIGETDATA_MACADDRESS,
                                sizeof(localMac), localMac);
    if (macBytes < (int)sizeof(localMac)) {
        consoleSelect(&topScreen);
        consoleClear();
        printf("Could not read Wi-Fi hardware ID.\n");
        while (1) {
            swiWaitForVBlank();
            scanKeys();
            if (keysDown() & KEY_START)
                break;
        }
        Wifi_DisableWifi();
        Wifi_Deinit();
        return 1;
    }

    localNonce = MakeNonce(localMac);

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        frameCounter++;

        ProcessReceivedPackets();

        u16 keys = keysHeld();
        u8 packetType = peerKnown ? NIFI_PACKET_DATA : NIFI_PACKET_HELLO;

        // Discovery beacons are sent at 10 Hz; once a peer is found,
        // stream compact input/sequence packets every VBlank.
        if (!peerKnown || (frameCounter % 6) == 0)
            SendNifiPacket(NIFI_PACKET_HELLO, keys);

        if (peerKnown)
            SendNifiPacket(packetType, keys);

        if (keysDown() & KEY_A) {
            txPackets = 0;
            rxPackets = 0;
            lostPackets = 0;
            invalidPackets = 0;
            txErrors = 0;
            rxOverflowCount = 0;
            rxQueueOverflows = 0;
        }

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
