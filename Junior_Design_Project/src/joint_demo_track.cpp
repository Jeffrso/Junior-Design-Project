#include <Arduino.h>
#include <WiFi.h>
#include <WebSocketsClient.h>
#include "esp32_secrets.h"
#include "motor_driver.h"
#include "distance.h"
#include "lane_follow.h"
#include "color_sense.h"
#include "joint_demo_track.h"

extern void setLaneColor(Colors c); // lane_follow.cpp

// In order the robot goes through:
typedef enum {
    STATE_INITIALIZE, // connect to server
    STATE_WAIT_START, // Bot 2: wait for "blue lane found"
    STATE_DRIVE_WALL_TURN,
    STATE_FIND_LANE,
    STATE_WAIT_ACK, // Bot 2: on red lane, wait for Bot 1's ack
    STATE_LANE_FOLLOW,
    STATE_WAIT_YELLOW, // at yellow lane, wait our turn
    STATE_RETURN_HOME,
    STATE_WAIT_BOT2_HOME, // Bot 1: wait for Bot 2 "returned"
    STATE_IDLE
} JointState;

static JointState currentState = STATE_INITIALIZE;
static const int STRAIGHT_PWM = 45;
static Colors targetColor = RED_t;
static const bool BOT1 = (BOT_NUMBER == 1);

// Copied functions from solo_demo_track.cpp
static void setStop() {
    drive_forward(0, 0);
    drive_forward(1, 0);
}

static void setFoward() {
    drive_forward(0, STRAIGHT_PWM);
    drive_forward(1, STRAIGHT_PWM);
}

static void turn180deg() {
    drive_forward(0, 0); // both motors forward
    drive_forward(1, 60);
    delay(3800);
}

static void turntiny() {
    drive_forward(0, 0); // both motors forward
    drive_forward(1, 50);
    delay(500);
}

static void turn90deg() {
    drive_forward(0, 0); // both motors forward
    drive_forward(1, 60);
    delay(1900);
}

static void startFinding(Colors color) {
    targetColor = color;
    setLaneColor(color);
    findLaneStart();
    currentState = STATE_FIND_LANE;
}

// Server: WiFi, login, posting, watching for the other bot's messages, etc.

static WebSocketsClient ws;
static bool wifiStarted = false;
static bool wsStarted = false;
static bool loggedIn = false;

// Messages we wait for: seen[i] goes true when WATCH[i] arrives (stays true)
static const char* WATCH[] = {MSG_BLUE_FOUND, MSG_RED_FOUND, MSG_ACK, MSG_BOT1_RETURNED, MSG_BOT2_RETURNED};
static const int NUM_WATCH = sizeof(WATCH) / sizeof(WATCH[0]);
static bool seen[NUM_WATCH] = {false};

static void onServerEvent(WStype_t type, uint8_t* payload, size_t length) {
    switch (type) {
        case WStype_CONNECTED:
            Serial.println("connected to server, logging in");
            ws.sendTXT(CLIENT_ID); // first message must be an approved ID
            break;

        case WStype_TEXT: {
            String m = "";
            for (size_t i = 0; i < length; i++) {
                m += (char)payload[i];
            }
            Serial.printf("server: %s\n", m.c_str());
            if (m.indexOf("\"authenticated\"") >= 0 && m.indexOf("\"ok\"") >= 0) {
                loggedIn = true;
            }
            if (m.indexOf("\"error\"") >= 0) {
                Serial.println("server said error (ID not approved?)");
            }
            for (int i = 0; i < NUM_WATCH; i++) {
                if (m.indexOf(WATCH[i]) >= 0) {
                    seen[i] = true;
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

// Call every loop: connects WiFi, then server, then reads messages
static void serverUpdate() {
    if (!wifiStarted) {
        WiFi.begin(SECRET_SSID, SECRET_PASS);
        wifiStarted = true;
        Serial.println("connecting to WiFi " SECRET_SSID);
    }
    if (WiFi.status() != WL_CONNECTED) {
        return;
    }
    if (!wsStarted) {
        if (USE_LAPTOP_SERVER) {
            Serial.println("USING LAPTOP TEST SERVER " LAPTOP_IP ", not the class server");
            ws.begin(LAPTOP_IP, LAPTOP_PORT, "/ws");
        } else {
            ws.begin(CLASS_SERVER_IP, CLASS_SERVER_PORT, "/ws");
        }
        ws.onEvent(onServerEvent);
        ws.setReconnectInterval(5000);
        ws.enableHeartbeat(15000, 3000, 2);
        wsStarted = true;
    }
    ws.loop();
}

// true once the other bot's msg has arrived (even if it came while we were busy!)
static bool heard(const char* msg) {
    for (int i = 0; i < NUM_WATCH; i++) {
        if (strcmp(WATCH[i], msg) == 0) {
            return seen[i];
        }
    }
    return false;
}

// Post msg to server, retrying until it goes through
static void post(const char* msg) {
    while (!(loggedIn && ws.sendTXT(msg))) {
        serverUpdate();
        delay(10);
    }
    Serial.printf("posted \"%s\"\n", msg);
}

// External signal: stop and flash both color sensor LEDs white n times (1 = starting, 2 = ack, 3 = home)
static void flashSignal(int n, const char* what) {
    setStop();
    Serial.printf("SIGNAL x%d: %s\n", n, what);
    for (int i = 0; i < 2 * n; i++) {
        for (int s = 0; s < NUM_SENSORS; s++) {
            for (int c = 0; c < NUM_COLORS; c++) {
                digitalWrite(LED_PINS[s][c], i % 2 == 0 ? HIGH : LOW);
            }
        }
        delay(300);
    }
}

// Func for why ESP32 last restarted, sent with MSG_ONLINE
static const char* resetReason() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON:
            return "power on";
        case ESP_RST_EXT:
            return "reset pin";
        case ESP_RST_SW:
            return "software";
        case ESP_RST_PANIC:
            return "CRASH (panic)";
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:
            return "CRASH (watchdog)";
        case ESP_RST_BROWNOUT:
            return "BROWNOUT (low voltage)";
        default:
            return "other";
    }
}

// JOINT RUN
void jointDemoUpdate() {
    serverUpdate();

    switch (currentState) {
        case STATE_INITIALIZE:
        // wait for server login, then same 3 s as solo demo
        if (!loggedIn) break;
        delay(3000);
        post((String(MSG_ONLINE) + " (last reset: " + resetReason() + ")").c_str());
        if (BOT1) {
            flashSignal(1, "Bot 1 starting");
            currentState = STATE_DRIVE_WALL_TURN;
        } else {
            Serial.println("W: Bot 2 waiting for \"blue lane found\"");
            currentState = STATE_WAIT_START;
        }
        break;

        case STATE_WAIT_START:
        // Bot 2: start once Bot 1 is on blue lane
        setStop();
        if (heard(MSG_BLUE_FOUND)) {
            flashSignal(1, "Bot 2 starting");
            currentState = STATE_DRIVE_WALL_TURN;
        }
        break;

        case STATE_DRIVE_WALL_TURN:
        // drive straight into wall (Bot 1: Bot 2) then stop, turn around, look for our lane
        drive_forward(1, STRAIGHT_PWM);
        drive_forward(0, STRAIGHT_PWM);

        if (collisionUpdate()) {
            setStop();
            delay(50);
            turn180deg();
            delay(50);
            startFinding(BOT1 ? BLUE_t : RED_t);
        }
        break;

        case STATE_FIND_LANE:
        setFoward();
        if (findLaneUpdate()) { // stops on lane
            // Any waiting happens here, BEFORE tiny turn, so turntiny() always goes
            // straight into lane following like solo demo
            if (targetColor == YELLOW_t) {
                currentState = STATE_WAIT_YELLOW; // wait our turn on yellow
            } else if (BOT1) {
                post(MSG_BLUE_FOUND); // Bot 2 may start
                turntiny();
                currentState = STATE_LANE_FOLLOW;
            } else {
                post(MSG_RED_FOUND); // Bot 1 may take yellow
                Serial.println("Bot 2 waiting for ack");
                currentState = STATE_WAIT_ACK;
            }
        }
        break;

        case STATE_WAIT_ACK:
        // Bot 2: stay at red lane until Bot 1 acks, then same as solo
        setStop();
        if (heard(MSG_ACK)) {
            turntiny();
            currentState = STATE_LANE_FOLLOW;
        }
        break;

        case STATE_LANE_FOLLOW:
        laneFollowStart();

        if (collisionUpdate()) {
            laneFollowStop();
            if (targetColor != YELLOW_t) {
                turn90deg();
                startFinding(YELLOW_t);
            } else {
                turn90deg();
                currentState = STATE_RETURN_HOME;
            }
        } else {
            laneFollowUpdate();
        }
        break;

        case STATE_WAIT_YELLOW:
        // Bot 1 waits for "red lane found" (then acks), Bot 2 waits for Bot 1 home
        setStop();
        if (heard(BOT1 ? MSG_RED_FOUND : MSG_BOT1_RETURNED)) {
            if (BOT1) {
                flashSignal(2, "Bot 1 ack: red lane found");
                post(MSG_ACK); // Bot 2 may continue to yellow start
            }
            turntiny(); // same as solo
            currentState = STATE_LANE_FOLLOW;
        }
        break;

        case STATE_RETURN_HOME:
        drive_forward(1, STRAIGHT_PWM);
        drive_forward(0, STRAIGHT_PWM);

        if (collisionUpdate()) {
            setStop();
            flashSignal(3, BOT1 ? "Bot 1 home" : "Bot 2 home");
            post(BOT1 ? MSG_BOT1_RETURNED : MSG_BOT2_RETURNED);
            currentState = BOT1 ? STATE_WAIT_BOT2_HOME : STATE_IDLE;
        }
        break;

        case STATE_WAIT_BOT2_HOME:
        // Bot 1: acknowledge Bot 2 is home
        setStop();
        if (heard(MSG_BOT2_RETURNED)) {
            flashSignal(2, "Bot 1 ack: Bot 2 home");
            currentState = STATE_IDLE;
        }
        break;

        case STATE_IDLE:
        setStop();
        break;

        default:
        break;
    }
}
