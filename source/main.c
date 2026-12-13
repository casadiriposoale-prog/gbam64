// SPDX-License-Identifier: MIT
// GBA Wireless Link 0.1 - DS local wireless diagnostic
// Uses the official BlocksDS DSWiFi local multiplayer API.
// This is a transport test, not yet a GBA Link Cable emulator.

#include <stdio.h>
#include <nds.h>
#include <dswifi9.h>

#define GWL_GAME_ID 0x4742574Cu
#define GWL_MAGIC   0x47424C4Bu
#define GWL_CHANNEL 6

typedef struct {
    u32 magic;
    u32 sequence;
    u16 buttons;
    u16 frame;
} HostPacket;

typedef struct {
    u32 magic;
    u32 sequence;
    u32 host_sequence_seen;
    u16 buttons;
    u16 frame;
} ClientPacket;

static PrintConsole topScreen;
static PrintConsole bottomScreen;
static Wifi_AccessPoint selectedAP;
static char localMac[13] = "unavailable";

static volatile u32 hostPacketsReceived;
static volatile u32 clientPacketsReceived;
static volatile u32 lastHostSequence;
static volatile u32 lastClientSequence;
static volatile u32 lastClientHostEcho;
static volatile u16 lastHostButtons;
static volatile u16 lastClientButtons;
static volatile u32 invalidPackets;

static HostPacket hostPacket;
static ClientPacket clientPacket;

static void ReadLocalMac(void)
{
    u8 mac[6];
    int bytes = Wifi_GetData(WIFIGETDATA_MACADDRESS, sizeof(mac), mac);

    if (bytes < (int)sizeof(mac))
        return;

    snprintf(localMac, sizeof(localMac), "%02X%02X%02X%02X%02X%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

static void ResetStats(void)
{
    hostPacketsReceived = 0;
    clientPacketsReceived = 0;
    lastHostSequence = 0;
    lastClientSequence = 0;
    lastClientHostEcho = 0;
    lastHostButtons = 0;
    lastClientButtons = 0;
    invalidPackets = 0;
    hostPacket.sequence = 0;
    clientPacket.sequence = 0;
}

static void FromClientPacketHandler(Wifi_MPPacketType type, int aid,
                                    int base, int len)
{
    ClientPacket packet;

    if (type != WIFI_MPTYPE_REPLY)
        return;

    if (len < (int)sizeof(packet) || aid < 1 ||
        aid > WIFI_MAX_MULTIPLAYER_CLIENTS) {
        invalidPackets++;
        return;
    }

    Wifi_RxRawReadPacket(base, sizeof(packet), &packet);

    if (packet.magic != GWL_MAGIC) {
        invalidPackets++;
        return;
    }

    lastClientSequence = packet.sequence;
    lastClientHostEcho = packet.host_sequence_seen;
    lastClientButtons = packet.buttons;
    hostPacketsReceived++;
}

static void FromHostPacketHandler(Wifi_MPPacketType type, int base, int len)
{
    HostPacket packet;

    if (type != WIFI_MPTYPE_CMD)
        return;

    if (len < (int)sizeof(packet)) {
        invalidPackets++;
        return;
    }

    Wifi_RxRawReadPacket(base, sizeof(packet), &packet);

    if (packet.magic != GWL_MAGIC) {
        invalidPackets++;
        return;
    }

    lastHostSequence = packet.sequence;
    lastHostButtons = packet.buttons;
    clientPacketsReceived++;
}

static void WaitForReturn(const char *message)
{
    consoleSelect(&bottomScreen);
    consoleClear();
    printf("%s\n\n", message);
    printf("Press B or START to return.\n");

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        if (keysDown() & (KEY_B | KEY_START))
            break;
    }
}

static void HostMode(void)
{
    ResetStats();

    consoleSelect(&topScreen);
    consoleClear();
    printf("GBA WIRELESS LINK 0.2\n");
    printf("HOST MODE\n");

    consoleSelect(&bottomScreen);
    consoleClear();
    printf("Starting local host...\n");

    // One client for the first hardware test.
    Wifi_MultiplayerHostMode(1, sizeof(HostPacket), sizeof(ClientPacket));
    Wifi_MultiplayerFromClientSetPacketHandler(FromClientPacketHandler);

    while (!Wifi_LibraryModeReady())
        cothread_yield_irq(IRQ_VBLANK);

    Wifi_SetChannel(GWL_CHANNEL);
    Wifi_MultiplayerAllowNewClients(true);
    Wifi_BeaconStart("GBA-WLINK", GWL_GAME_ID);

    cothread_yield_irq(IRQ_VBLANK);
    cothread_yield_irq(IRQ_VBLANK);

    while (1) {
        cothread_yield_irq(IRQ_VBLANK);
        scanKeys();

        if (keysDown() & KEY_START)
            break;

        int clients = Wifi_MultiplayerGetNumClients();

        if (clients > 0) {
            hostPacket.magic = GWL_MAGIC;
            hostPacket.sequence++;
            hostPacket.buttons = keysHeld();
            hostPacket.frame = (u16)hostPacket.sequence;

            Wifi_MultiplayerHostCmdTxFrame(&hostPacket, sizeof(hostPacket));
        }

        consoleSelect(&bottomScreen);
        consoleClear();
        printf("HOST: GBA-WLINK\n\n");
        printf("Clients: %d / 1\n", clients);
        printf("Replies received: %lu\n",
                (unsigned long)hostPacketsReceived);
        printf("Last client seq: %lu\n",
                (unsigned long)lastClientSequence);
        printf("Client saw host seq: %lu\n",
                (unsigned long)lastClientHostEcho);
        printf("Client buttons: %04X\n", lastClientButtons);
        printf("Invalid packets: %lu\n",
                (unsigned long)invalidPackets);
        printf("\nHold buttons to test input.\n");
        printf("START: disconnect\n");
    }

    Wifi_MultiplayerAllowNewClients(false);
    Wifi_IdleMode();
}

static bool FindOurHost(void)
{
    int count = Wifi_GetNumAP();

    for (int i = 0; i < count; i++) {
        Wifi_AccessPoint ap;
        Wifi_GetAPData(i, &ap);

        if (ap.nintendo.game_id == GWL_GAME_ID &&
            ap.nintendo.allows_connections) {
            selectedAP = ap;
            return true;
        }
    }

    return false;
}

static void ClientMode(void)
{
    ResetStats();

    consoleSelect(&topScreen);
    consoleClear();
    printf("GBA WIRELESS LINK 0.2\n");
    printf("JOIN MODE\n");

    consoleSelect(&bottomScreen);
    consoleClear();
    printf("Starting client mode...\n");

    Wifi_MultiplayerClientMode(sizeof(ClientPacket));
    Wifi_MultiplayerFromHostSetPacketHandler(FromHostPacketHandler);

    while (!Wifi_LibraryModeReady())
        cothread_yield_irq(IRQ_VBLANK);

    Wifi_ScanMode();

    while (!FindOurHost()) {
        cothread_yield_irq(IRQ_VBLANK);
        scanKeys();

        if (keysDown() & KEY_B) {
            Wifi_IdleMode();
            return;
        }

        consoleSelect(&bottomScreen);
        consoleClear();
        printf("JOIN: searching...\n\n");
        printf("Looking for GBA-WLINK.\n");
        printf("Keep HOST nearby.\n\n");
        printf("B: cancel\n");
        printf("Access points: %d\n", Wifi_GetNumAP());
    }

    consoleSelect(&bottomScreen);
    consoleClear();
    printf("Found GBA-WLINK!\n");
    printf("Channel: %d\n", selectedAP.channel);
    printf("Connecting...\n");

    Wifi_ConnectOpenAP(&selectedAP);

    int oldStatus = -1;

    while (1) {
        cothread_yield_irq(IRQ_VBLANK);
        scanKeys();

        if (keysDown() & KEY_B) {
            Wifi_IdleMode();
            return;
        }

        int status = Wifi_AssocStatus();

        if (status != oldStatus) {
            oldStatus = status;
            consoleSelect(&bottomScreen);
            consoleClear();
            printf("Connecting to GBA-WLINK\n\n");
            if (status >= 0 && status < 7)
                printf("%s\n", ASSOCSTATUS_STRINGS[status]);
        }

        if (status == ASSOCSTATUS_CANNOTCONNECT) {
            WaitForReturn("Connection failed.");
            Wifi_IdleMode();
            return;
        }

        if (status == ASSOCSTATUS_ASSOCIATED)
            break;
    }

    while (1) {
        cothread_yield_irq(IRQ_VBLANK);
        scanKeys();

        if (keysDown() & KEY_START)
            break;

        clientPacket.magic = GWL_MAGIC;
        clientPacket.sequence++;
        clientPacket.host_sequence_seen = lastHostSequence;
        clientPacket.buttons = keysHeld();
        clientPacket.frame = (u16)clientPacket.sequence;

        Wifi_MultiplayerClientReplyTxFrame(&clientPacket,
                                           sizeof(clientPacket));

        consoleSelect(&bottomScreen);
        consoleClear();
        printf("JOINED: GBA-WLINK\n\n");
        printf("Host packets: %lu\n",
                (unsigned long)clientPacketsReceived);
        printf("Last host seq: %lu\n",
                (unsigned long)lastHostSequence);
        printf("Host buttons: %04X\n", lastHostButtons);
        printf("Replies prepared: %lu\n",
                (unsigned long)clientPacket.sequence);
        printf("Invalid packets: %lu\n",
                (unsigned long)invalidPackets);
        printf("\nHold buttons to test input.\n");
        printf("START: disconnect\n");
    }

    Wifi_IdleMode();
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

    printf("GBA WIRELESS LINK 0.2\n");
    printf("Initializing DS-mode Wi-Fi...\n");

    if (!Wifi_InitDefault(INIT_ONLY | WIFI_LOCAL_ONLY)) {
        printf("Wi-Fi initialization failed.\n");
        while (1) {
            swiWaitForVBlank();
            scanKeys();
            if (keysDown() & KEY_START)
                return 1;
        }
    }

    while (!Wifi_LibraryModeReady())
        cothread_yield_irq(IRQ_VBLANK);
    ReadLocalMac();

    while (1) {
        consoleSelect(&topScreen);
        consoleClear();
        printf("GBA WIRELESS LINK 0.2\n");
        printf("LOCAL MULTIPLAYER TEST\n");
        printf("WI-FI MAC: %s\n\n", localMac);
        printf("X: HOST (create room)\n");
        printf("Y: JOIN (find room)\n");
        printf("START: EXIT\n");

        consoleSelect(&bottomScreen);
        consoleClear();
        printf("Start HOST first, then JOIN.\n\n");
        printf("New 3DS: TWiLight Menu++\n");
        printf("DS: R4 flashcart\n");
        printf("No router / Internet needed.\n");

        while (1) {
            swiWaitForVBlank();
            scanKeys();

            u16 keys = keysDown();

            if (keys & KEY_X) {
                HostMode();
                break;
            }

            if (keys & KEY_Y) {
                ClientMode();
                break;
            }

            if (keys & KEY_START) {
                Wifi_DisableWifi();
                return 0;
            }
        }
    }

    return 0;
}
