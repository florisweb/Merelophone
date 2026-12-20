#include "config.h"

#include <WiFi.h>
#include <WiFiMulti.h>
#include <WebSocketsClient.h>


WiFiMulti wiFiMulti;
WebSocketsClient webSocket;

static uint32_t lastHeartBeat = 0;
static const uint32_t heartbeatFrequency = 10000;  // ms
static void webSocketEvent(WStype_t type, uint8_t* payload, size_t length);
static void hexdump(const void* mem, uint32_t len);




const char* reasonText(uint8_t r) {
  switch (r) {
    case 2: return "AUTH_EXPIRE (authentication expired)";
    case 4: return "ASSOC_EXPIRE";
    case 5: return "ASSOC_TOOMANY (router has no free client slots)";
    case 6: return "NOT_AUTHED";
    case 8: return "ASSOC_LEAVE (link ended: your own disconnect, or the router)";
    case 15: return "4WAY_HANDSHAKE_TIMEOUT (usually wrong password)";
    case 200: return "BEACON_TIMEOUT (signal lost)";
    case 201: return "NO_AP_FOUND (network not visible)";
    case 202: return "AUTH_FAIL (authentication failed)";
    case 203: return "ASSOC_FAIL";
    case 204: return "HANDSHAKE_TIMEOUT";
    case 205: return "CONNECTION_FAIL";
    default: return "other";
  }
}

void onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      Serial.println("Associated with the access point");
      break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.print("Got IP: ");
      Serial.println(WiFi.localIP());
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      {
        uint8_t r = info.wifi_sta_disconnected.reason;
        Serial.printf("Disconnected, reason %u: %s\n", r, reasonText(r));
        break;
      }
    default:
      break;
  }
}


void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);

  delay(1000);
  Serial.println("Waking up...");
  delay(1000);

  pinMode(LED_BUILTIN, OUTPUT);

  Serial.println(ESP.getChipModel());
  Serial.println(ESP.getChipRevision());
  Serial.println(ESP.getSdkVersion());

  // ----- WiFi SETUP -----
  int numSsid = WiFi.scanNetworks();
  if (numSsid == -1) {
    Serial.println("Couldn't get a wifi connection");
  } else {
    // print the list of networks seen:
    Serial.print("number of available networks:");
    Serial.println(numSsid);

    // print the network number and name for each network found:
    for (int i = 0; i < numSsid; i++) {
      Serial.print(i);
      Serial.print(") ");
      Serial.print(WiFi.SSID(i));
      Serial.print("\tSignal: ");
      Serial.print(WiFi.RSSI(i));
      Serial.print(" dBm");
      Serial.print("\tEncryption: ");
      Serial.println(WiFi.encryptionType(i));
    }
  }

  WiFi.onEvent(onWiFiEvent);
  WiFi.mode(WIFI_STA);
  // WiFi.setTxPower(WIFI_POWER_8_5dBm);
  for (int i = 0; i < CONF_NETWORK_COUNT; i++) {
    wiFiMulti.addAP(CONF_SSIDs[i], CONF_Passwords[i]);
    Serial.printf("Added network: %s\n", CONF_SSIDs[i]);
  }

  while (wiFiMulti.run() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }
  // Serial.println("-> Connected!");

  // webSocket.begin(CONF_ServerIP, CONF_ServerPort, "/");
  // webSocket.onEvent(webSocketEvent);
  // webSocket.setReconnectInterval(5000);  // try every 5000 again if connection has failed
}



void loop() {
  uint32_t deltaHeartbeat = millis() - lastHeartBeat;
  if (deltaHeartbeat > heartbeatFrequency * 2 && webSocket.isConnected()) {
    Serial.println("Disconnected due to 2 missing heartbeats");
    webSocket.disconnect();
  }

  webSocket.loop();

  delay(1);
}





static void webSocketEvent(WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      Serial.printf("[WSc] Disconnected!\n");
      break;
    case WStype_CONNECTED:
      Serial.printf("[WSc] Connected to url: %s\n", payload);
      lastHeartBeat = millis();
      // webSocket.sendTXT("{\"id\":\"" + deviceId + "\", \"key\": \"" + deviceKey + "\", \"requestId\": \"" + String(random(0, 10000)) + "\"}");
      break;
    case WStype_TEXT:
      Serial.printf("[WS] Received: %s", payload);

      break;
    case WStype_BIN:
      hexdump(payload, length);
      // webSocket.sendBIN(payload, length);
      break;
    case WStype_ERROR:
    case WStype_FRAGMENT_TEXT_START:
    case WStype_FRAGMENT_BIN_START:
    case WStype_FRAGMENT:
    case WStype_FRAGMENT_FIN:
      break;
  }
}


static void hexdump(const void* mem, uint32_t len) {
  const uint8_t* src = (const uint8_t*)mem;
  Serial.printf("\n[HEXDUMP] Address: 0x%08X len: 0x%X (%d)", (ptrdiff_t)src, len, len);
  for (uint32_t i = 0; i < len; i++) {
    if (i % 16 == 0) {
      Serial.printf("\n[0x%08X] 0x%08X: ", (ptrdiff_t)src, i);
    }
    Serial.printf("%02X ", *src);
    src++;
  }
  Serial.printf("\n");
}
