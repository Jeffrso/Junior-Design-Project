#pragma once

// true = run joint demo
const bool JOINT_MODE = true;

// 1 = starts lower left (blue lane), 2 = starts upper left (red lane)
const int BOT_NUMBER = 2;

// Server stuff
const bool USE_LAPTOP_SERVER = true;
#define LAPTOP_IP "10.5.15.222"
const uint16_t LAPTOP_PORT = 8765;
#define CLASS_SERVER_IP "10.5.9.24"
const uint16_t CLASS_SERVER_PORT = 80;
#define CLIENT_ID "BITBANGER123" // first message to the server

// Messages both bots post / watch for
#define JOINT_TAG "BITBANGER:"
#define MSG_ONLINE JOINT_TAG "online" // post this once logged in (for test script)
#define MSG_BLUE_FOUND JOINT_TAG "blue lane found" // Bot 1 -> Bot 2: start
#define MSG_RED_FOUND "DJKP5" // Bot 2 -> Bot 1: take yellow (what the other team expects)
#define MSG_ACK JOINT_TAG "acknowledged" // Bot 1 -> Bot 2: continue to yellow start
#define MSG_BOT1_RETURNED JOINT_TAG "bot returned" // Bot 1 -> Bot 2: take yellow
#define MSG_BOT2_RETURNED JOINT_TAG "bot2 returned" // Bot 2 -> Bot 1: done

void jointDemoUpdate(); // call every pass through loop()
