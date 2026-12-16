#include <Arduino.h>
#include <WiFi.h>
#include <WebSocketsClient.h>
#include <driver/rmt.h>
#include "esp32_secrets.h"
#include "motor_driver.h"
#include "distance.h"
#include "lane_follow.h"
#include "color_sense.h"
#include "joint_demo_track.h"

extern void setLaneColor(Colors c); // lane_follow.cpp

typedef enum {
    STATE_INITIALIZE, // solo: STATE_INITIALIZE (+ connect to server)
    STATE_WAIT_START, // (joint only) Bot 2 wait for blue lane found
    STATE_DRIVE_TO_WALL, // solo: STATE_DRIVE_WALL_TURN
    STATE_FIND_FIRST_LANE, // solo: STATE_FIND_LANE (red/blue)
    STATE_FOLLOW_FIRST_LANE, // solo: STATE_LANE_FOLLOW (red/blue)
    STATE_FIND_YELLOW, // solo: STATE_FIND_LANE (yellow), stops when yellow is first seen
    STATE_WAIT_YELLOW, // (joint only) wait our turn, then rest of solo's FIND_LANE
    STATE_FOLLOW_YELLOW, // solo: STATE_LANE_FOLLOW (yellow)
    STATE_DRIVE_HOME, // solo: STATE_RETURN_HOME (+ flash, post home message)
    STATE_WAIT_BOT2_HOME, // (joint only) Bot 1 waits for Bot 2 home
    STATE_DONE // solo: STATE_IDLE
} JointState;

static const char* STATE_NAMES[] = {
    "INITIALIZE", "WAIT_START", "DRIVE_TO_WALL", "FIND_FIRST_LANE",
    "FOLLOW_FIRST_LANE", "FIND_YELLOW", "WAIT_YELLOW", "FOLLOW_YELLOW", "DRIVE_HOME",
    "WAIT_BOT2_HOME", "DONE"
};

static JointState currentState = STATE_INITIALIZE;

// Change step + print
static void goTo(JointState s, const char* why) {
    currentState = s;
    Serial.printf("[STEP %s] %s\n", STATE_NAMES[s], why);
}

static const int STRAIGHT_PWM = 50;
static Colors targetColor = RED_t;
bool BOT1 = (BOT_NUMBER == 1);

// What WE post
static const char* SEND_LANE_FOUND = BOT1 ? B1_SEND_BLUE_FOUND : B2_SEND_RED_FOUND;
static const char* SEND_HOME = BOT1 ? B1_SEND_HOME : B2_SEND_HOME;

// ON-BOARD RGB LED (pin 38)
// RED = connecting to WiFi/server, BLUE = waiting for the other bot
// GREEN = driving, WHITE flashes = signal (1 start, 2 ack, 3 home), PURPLE = done
static const uint8_t RGB_LED_PIN = 38;

// Only writes to LED when color changes (same as team_states.cpp)
static void setLed(uint8_t r, uint8_t g, uint8_t b) {
    static uint32_t last = 0xFFFFFFFF;
    static bool ledDriverStarted = false;
    uint32_t c = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    if (c == last) {
        return;
    }
    last = c;
    digitalWrite(RGB_LED_PIN, LOW);
    delayMicroseconds(300);
    if (ledDriverStarted) {
        rmt_set_gpio(RMT_CHANNEL_0, RMT_MODE_TX, (gpio_num_t)RGB_LED_PIN, false);
    }
    neopixelWrite(RGB_LED_PIN, r, g, b);
    ledDriverStarted = true;
    pinMode(RGB_LED_PIN, OUTPUT);
    digitalWrite(RGB_LED_PIN, LOW);
}
static void ledConnecting() { setLed(40, 0, 0); }
static void ledWaiting() { setLed(0, 0, 40); }
static void ledDriving() { setLed(0, 40, 0); }
static void ledDone() { setLed(30, 0, 30); }

// WEBSOCKET (same approach as web.cpp):
//   wsConnect() - once at start: WiFi, server, login (waits until done)
//   wsSend(msg) - post a message to server
//   wsReceive(msg) - read new messages; true once msg has arrived
//                    (wsReceive() with no msg just keeps the connection going)

static WebSocketsClient ws;
static bool loggedIn = false;

// Messages we wait for: seen[i] goes true when WATCH[i] arrives (stays true,
// so a message that came while we were busy turning isn't lost)
static const char* WATCH[] = {B2_WAIT_BLUE_FOUND, B2_WAIT_BOT1_HOME, B1_WAIT_RED_FOUND, B1_WAIT_BOT2_HOME};
static const int NUM_WATCH = sizeof(WATCH) / sizeof(WATCH[0]);
static bool seen[NUM_WATCH] = {false};

// void determine_bot_j() {
//     pinMode(46, INPUT);
//     pinMode(47, OUTPUT);
//     pinMode(48, OUTPUT);

//     digitalWrite(47, HIGH);
//     digitalWrite(48, LOW);
//     delay(500);
//     if (digitalRead(46) == HIGH) {
//         BOT_NUMBER = 1;
//     } else {
//         BOT_NUMBER = 2;
//     }
// }

// Called by ws.loop() (inside wsReceive) for everything the server does
static void onServerEvent(WStype_t type, uint8_t* payload, size_t length) {
    switch (type) {
        case WStype_CONNECTED:
            Serial.println("connected to server, logging in as " CLIENT_ID);
            ws.sendTXT(CLIENT_ID); // first message must be an approved ID
            break;

        case WStype_TEXT: {
            String m = "";
            for (size_t i = 0; i < length; i++) {
                m += (char)payload[i];
            }
            Serial.printf("received: %s\n", m.c_str());
            if (m.indexOf("\"authenticated\"") >= 0 && m.indexOf("\"ok\"") >= 0) {
                loggedIn = true;
                Serial.println("logged in");
            }
            if (m.indexOf("\"error\"") >= 0) {
                loggedIn = false;
                Serial.println("server said error (ID not approved?)");
            }
            for (int i = 0; i < NUM_WATCH; i++) {
                if (!seen[i] && m.indexOf(WATCH[i]) >= 0) {
                    seen[i] = true;
                    Serial.printf(">>> got \"%s\"\n", WATCH[i]);
                }
            }
            break;
        }

        case WStype_DISCONNECTED:
            loggedIn = false;
            Serial.println("disconnected from server (retries every 5 s)");
            break;

        default:
            break;
    }
}

// 1) Connect to WiFi + server and log in. Waits until logged in.
static void wsConnect() {
    Serial.print("connecting to WiFi " SECRET_SSID);
    WiFi.begin(SECRET_SSID, SECRET_PASS);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.print("\nWiFi connected, robot IP ");
    Serial.println(WiFi.localIP());

    Serial.println("connecting to class server " CLASS_SERVER_IP);
    ws.begin(CLASS_SERVER_IP, CLASS_SERVER_PORT, "/ws");
    ws.onEvent(onServerEvent);
    ws.setReconnectInterval(5000);
    ws.enableHeartbeat(15000, 3000, 2);

    while (!loggedIn) {
        ws.loop();
        delay(10);
    }
}

// 2) Post msg to server (keeps retrying until it goes through)
static void wsSend(const char* msg) {
    while (!(loggedIn && ws.sendTXT(msg))) {
        ws.loop();
        delay(10);
    }
    Serial.printf("sent \"%s\"\n", msg);
}

// SOLO TEST: what we type in Serial Monitor gets posted to the server
static void readTypedMessages() {
    if (!SOLO_TEST || !loggedIn || !Serial.available()) {
        return;
    }
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) return;
    // 1 / 2 = the other bot's two messages, in order
    if (line == "1") line = BOT1 ? B1_WAIT_RED_FOUND : B2_WAIT_BLUE_FOUND;
    else if (line == "2") line = BOT1 ? B1_WAIT_BOT2_HOME : B2_WAIT_BOT1_HOME;
    Serial.print("[you as other bot] ");
    wsSend(line.c_str());
}

// 3) Read new messages from server. Call often (every loop).
//    Returns true once msg has arrived.
static bool wsReceive(const char* msg = nullptr) {
    ws.loop();
    readTypedMessages(); // SOLO_TEST only
    if (msg == nullptr) {
        return false;
    }
    for (int i = 0; i < NUM_WATCH; i++) {
        if (strcmp(WATCH[i], msg) == 0) {
            return seen[i];
        }
    }
    Serial.printf("RECEIVED %s\n", msg);
    return false;
}

// delay() that keeps reading the server, so messages aren't stuck while turning
static void waitMs(unsigned long ms) {
    unsigned long start = millis();
    while (millis() - start < ms) {
        wsReceive();
        delay(5);
    }
}

// MOVES (from solo_demo_track.cpp)
static void setStop() {
    drive_forward(0, 0);
    drive_forward(1, 0);
}

static void setForward() {
    drive_forward(0, STRAIGHT_PWM);
    drive_forward(1, STRAIGHT_PWM);
}


static void turn90() {
    if (BOT1) turn90deg(LEFT);
    else turn90deg(RIGHT);
}

static void turnYellow() {
    if (BOT1) turnOnYellow(LEFT);
    else turnOnYellow(RIGHT);
}


// Set up lane finding / following for a color (same as solo demo's startFinding)
static void startFinding(Colors color) {
    targetColor = color;
    setLaneColor(color);
    findLaneStart();
}

// External signal: stop and flash RGB LED + both color sensor LEDs white n times
// (1 = starting, 2 = ack, 3 = home)
static void flashSignal(int n, const char* what) {
    setStop();
    Serial.printf("SIGNAL x%d: %s\n", n, what);
    for (int i = 0; i < 2 * n; i++) {
        bool on = (i % 2 == 0);
        setLed(on ? 60 : 0, on ? 60 : 0, on ? 60 : 0);
        for (int s = 0; s < NUM_SENSORS; s++) {
            for (int c = 0; c < NUM_COLORS; c++) {
                if (LED_PINS[s][c] != RGB_LED_PIN) { // pin 38 = on-board LED, set above
                    digitalWrite(LED_PINS[s][c], on ? HIGH : LOW);
                }
            }
        }
        waitMs(300);
    }
}

// JOINT RUN
void jointDemoUpdate() {
    wsReceive(); // read new server messages every loop

    switch (currentState) {
        case STATE_INITIALIZE:
            // connect + log in (waits here), then same 3 s as solo demo
            // determine_bot_j();
            // BOT1 = (BOT_NUMBER == 1);
            ledConnecting();
            wsConnect();
            if (SOLO_TEST) {
                Serial.println(BOT1 ? "SOLO TEST: you are Bot 2. Type 1 = \"" B1_WAIT_RED_FOUND "\", 2 = \"" B1_WAIT_BOT2_HOME "\""
                                    : "SOLO TEST: you are Bot 1. Type 1 = \"" B2_WAIT_BLUE_FOUND "\", 2 = \"" B2_WAIT_BOT1_HOME "\"");
            }
            ledWaiting();
            waitMs(3000);
            if (BOT1) {
                flashSignal(1, "Bot 1 starting");
                goTo(STATE_DRIVE_TO_WALL, "Bot 1 starts: straight until the wall");
            } else {
                goTo(STATE_WAIT_START, "Bot 2 waiting for \"" B2_WAIT_BLUE_FOUND "\"");
            }
            break;

        case STATE_WAIT_START:
            // Bot 2: start once Bot 1 is on blue lane
            setStop();
            ledWaiting();
            if (wsReceive(B2_WAIT_BLUE_FOUND)) {
                flashSignal(1, "Bot 2 starting");
                goTo(STATE_DRIVE_TO_WALL, "got blue lane found: straight until the wall");
            }
            break;

        case STATE_DRIVE_TO_WALL:
            // straight across the board until wall, then turn around (same as solo demo)
            ledDriving();
            drive_forward(1, 60);
            drive_forward(0, 60);
            if (collisionUpdate()) {
                setStop();
                waitMs(50);
                // Serial.println("wall: turning 180");
                if (BOT1) {
                    turn180butLess(RIGHT);
                } else {
                    turn180deg(LEFT);
                }
                
                waitMs(50);
                startFinding(BOT1 ? BLUE_t : RED_t);
                goTo(STATE_FIND_FIRST_LANE, BOT1 ? "turned around: straight back until BLUE lane"
                                                : "turned around: straight back until RED lane");
            }
            break;

        case STATE_FIND_FIRST_LANE:
            // straight back until our lane, then tiny turn onto it (same as solo demo)
            ledDriving();
            setForward();
            if (findLaneUpdate()) { // stops on lane
                setLaneColor(BLACK_t);
                while (!findLaneUpdate());
                setLaneColor(targetColor);
                
                wsSend(SEND_LANE_FOUND); // Bot 1: Bot 2 may start. Bot 2: Bot 1 may take yellow
                // Serial.println("lane found: tiny turn onto it");
                if(!BOT1) {
                    delay(3000);
                }
                 //give time for the teams bot to follow 
                 if(BOT1) {
                    turnTinyAgain(LEFT);
                 } else {
                    turn90();
                 }
                

                laneFollowStart();
              
                goTo(STATE_FOLLOW_FIRST_LANE, BOT1 ? "on blue: following it to the wall"
                                                : "on red: following it to the wall");
            }
            break;

        case STATE_FOLLOW_FIRST_LANE:
            // follow red (Bot 2) / blue (Bot 1) to wall, then right 90 and look for yellow
            ledDriving();
            if (collisionUpdate()) {
                laneFollowStop();
                // Serial.println("wall at end of lane: turning right 90");
                if (BOT1) {
                    turn_until_no_wall(LEFT);
                } else {
                     turn_until_no_wall(RIGHT);
                }
               
                startFinding(YELLOW_t);
                goTo(STATE_FIND_YELLOW, "straight until YELLOW lane");
            } else {
                laneFollowUpdate();
            }
            break;

        case STATE_FIND_YELLOW:
            // straight until yellow, then stop and wait our turn
            ledDriving();
            setForward();
            if (findLaneUpdate()) { // stops on lane
                setLaneColor(BLACK_t);
                while (!findLaneUpdate());
                setLaneColor(targetColor);
                // drive(60,60);
                // delay(100);
                
                goTo(STATE_WAIT_YELLOW, BOT1 ? "at yellow: waiting for \"" B1_WAIT_RED_FOUND "\""
                                            : "at yellow: waiting for \"" B2_WAIT_BOT1_HOME "\"");
            }
            break;

        case STATE_WAIT_YELLOW:
            // Bot 1 waits for "red lane found" (ack = LED flash), Bot 2 waits for Bot 1 home
            setStop();
            ledWaiting();
            if (wsReceive(BOT1 ? B1_WAIT_RED_FOUND : B2_WAIT_BOT1_HOME)) {
                if (BOT1) {
                    flashSignal(2, "Bot 1 ack: red lane found");
                }
                // setLaneColor(BLACK_t);
                // while (!findLaneUpdate());
                // setLaneColor(targetColor);
                // Serial.println("our turn: turn onto yellow");
                //turn90();
                turnYellow();
                 
       

                laneFollowStart();
                goTo(STATE_FOLLOW_YELLOW, "following yellow to the wall");
            }
            break;

        case STATE_FOLLOW_YELLOW:
            // follow yellow to wall, then right 90 toward home
            ledDriving();
            if (collisionUpdate()) {
                laneFollowStop();
                Serial.println("wall at end of yellow: turning right 90");
                 if (BOT1) {
                    turn_until_no_wall(LEFT);
                } else {
                     turn_until_no_wall(RIGHT);
                }
                goTo(STATE_DRIVE_HOME, "straight until the wall");
            } else {
                laneFollowUpdate();
            }
            break;

        case STATE_DRIVE_HOME:
            // straight until wall, then stop, signal, post "returned"
            ledDriving();
            setForward();
            if (collisionUpdate()) {
                setStop();
                flashSignal(3, BOT1 ? "Bot 1 home" : "Bot 2 home");
                wsSend(SEND_HOME);
                if (BOT1) {
                    goTo(STATE_WAIT_BOT2_HOME, "home: waiting for \"" B1_WAIT_BOT2_HOME "\"");
                } else {
                    goTo(STATE_DONE, "Bot 2 home: DONE");
                }
            }
            break;

        case STATE_WAIT_BOT2_HOME:
            // Bot 1: acknowledge Bot 2 is home
            setStop();
            ledWaiting();
            if (wsReceive(B1_WAIT_BOT2_HOME)) {
                flashSignal(2, "Bot 1 ack: Bot 2 home");
                goTo(STATE_DONE, "Bot 1: DONE");
            }
            break;

        case STATE_DONE:
            setStop();
            ledDone();
            break;

        default:
            break;
    }
}