#pragma once

// true = run joint demo
const bool JOINT_MODE = true;

const bool SOLO_TEST = false;

// 1 = starts lower left (blue lane), 2 = starts upper left (red lane)
const int BOT_NUMBER = 1;

// Server stuff
const bool USE_LAPTOP_SERVER = true;
#define LAPTOP_IP "10.5.15.222"
const uint16_t LAPTOP_PORT = 8765;
#define CLASS_SERVER_IP "10.5.9.24"
const uint16_t CLASS_SERVER_PORT = 80;
#define CLIENT_ID "BITBANGER124" // first message to the server

// Messages both bots post / watch for
// MESSAGES
// Nav #1: BOT 2
// #define B2_WAIT_BLUE_FOUND "BITBANGER:blue lane found" // they post (on blue) -> we start
// #define B2_SEND_RED_FOUND "DJKP5" // we post (on red) -> they take yellow
// #define B2_WAIT_BOT1_HOME "BITBANGER:bot returned" // they post (home) -> we take yellow
// #define B2_SEND_HOME "DJKP8" // we post (home)

// // Nav #2: BOT 1
// #define B1_SEND_BLUE_FOUND "DJKP1" // we post (on blue) -> they start
// #define B1_WAIT_RED_FOUND "BITBANGER:red lane found" // they post (on red) -> we flash (ack), take yellow
// #define B1_SEND_HOME "DJKP4" // we post (home)
// #define B1_WAIT_BOT2_HOME "BITBANGER:bot2 returned" // they post (home) -> we flash (ack), done



//for testing with our robots

// Nav #1: BOT 2
#define B2_WAIT_BLUE_FOUND "BITBANGER:blue lane found" // they post (on blue) -> we start
#define B2_SEND_RED_FOUND "BITBANGER:red lane found" // we post (on red) -> they take yellow
#define B2_WAIT_BOT1_HOME "BITBANGER:bot returned" // they post (home) -> we take yellow
#define B2_SEND_HOME "BITBANGER:bot2 returned" // we post (home)

// Nav #2: BOT 1
#define B1_SEND_BLUE_FOUND "BITBANGER:blue lane found" // we post (on blue) -> they start
#define B1_WAIT_RED_FOUND "DJKP1" // they post (on red) -> we flash (ack), take yellow
#define B1_SEND_HOME "BITBANGER:bot returned" // we post (home)
#define B1_WAIT_BOT2_HOME "BITBANGER:bot2 returned" // they post (home) -> we flash (ack), done


void jointDemoUpdate(); // call every pass through loop()
