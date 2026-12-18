#pragma once
#include "esp32_secrets.h"
#include <WebSockets.h>
#include <WebSocketsClient.h>

// Class server
#define CLASS_SERVER_IP "10.5.9.24"
const uint16_t CLASS_SERVER_PORT = 80;
#define CLIENT_ID "BITBANGER123" // first message to server


// MESSAGES
// Nav #1: BOT 2
#define B2_WAIT_BLUE_FOUND "BITBANGER:blue lane found" // they post (on blue) -> we start
#define B2_SEND_RED_FOUND "DJKP5" // we post (on red) -> they take yellow
#define B2_WAIT_BOT1_HOME "BITBANGER:bot returned" // they post (home) -> we take yellow
#define B2_SEND_HOME "DJKP8" // we post (home)

// Nav #2: BOT 1
#define B1_SEND_BLUE_FOUND "DJKP1" // we post (on blue) -> they start
#define B1_WAIT_RED_FOUND "BITBANGER:red lane found" // they post (on red) -> we flash (ack), take yellow
#define B1_SEND_HOME "DJKP4" // we post (home)
#define B1_WAIT_BOT2_HOME "BITBANGER:bot2 returned" // they post (home) -> we flash (ack), done



void onServerEvent(WStype_t type, uint8_t* payload, size_t length);
void wsConnect();
void wsSend(const char* msg);
bool wsReceive(const char* msg = nullptr);