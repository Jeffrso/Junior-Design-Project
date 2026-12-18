#include "web.h"

// Network Configuration
// Update to tufts_eecs and network password
const char* WIFI_SSID = SECRET_SSID;
const char* WIFI_PASSWORD = SECRET_PASS;

String message= "";
static WebSocketsClient ws;
static bool loggedIn = false;

bool authenticated = false;
unsigned long lastSendTime = 0;
static const char* WATCH[] = {B2_WAIT_BLUE_FOUND, B2_WAIT_BOT1_HOME, B1_WAIT_RED_FOUND, B1_WAIT_BOT2_HOME};
static const int NUM_WATCH = sizeof(WATCH) / sizeof(WATCH[0]);
static bool seen[NUM_WATCH] = {false};


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
// Called by ws.loop() (inside wsReceive) for everything the server does
void onServerEvent(WStype_t type, uint8_t* payload, size_t length) {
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

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
// 1) Connect to WiFi + server and log in. Waits until logged in.
void wsConnect() {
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

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
// 2) Post msg to server (keeps retrying until it goes through)
void wsSend(const char* msg) {
    while (!(loggedIn && ws.sendTXT(msg))) {
        ws.loop();
        delay(10);
    }
    Serial.printf("sent \"%s\"\n", msg);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
// 3) Read new messages from server. Call often (every loop).
//    Returns true once msg has arrived.
bool wsReceive(const char* msg) {
    ws.loop();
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

