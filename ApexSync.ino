#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <SPI.h>
#include <SD.h>
#include <Preferences.h>

#include "config.h"
#include "data_model.h"
#include "pfc_decode.h"
#include "sd_logger.h"
#include "tft_ui.h"
#include "web_ui.h"

extern ApexState g_state;

HardwareSerial& PFC = Serial1;
WiFiServer tcpBridge(TCP_BRIDGE_PORT);
WiFiClient tcpClient;

Preferences prefsMain;

static uint32_t lastButtonCheck = 0;
static bool lastButtonState = HIGH;

// ---------- WiFi AP ----------
void setupWiFiAP() {
  IPAddress ip(AP_IP[0], AP_IP[1], AP_IP[2], AP_IP[3]);
  IPAddress gw(AP_GW[0], AP_GW[1], AP_GW[2], AP_GW[3]);
  IPAddress mask(AP_SUBNET[0], AP_SUBNET[1], AP_SUBNET[2], AP_SUBNET[3]);

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(ip, gw, mask);
  WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);
}

// ---------- Button handling ----------
void handleButton() {
  uint32_t now = millis();
  if (now - lastButtonCheck < 50) return;
  lastButtonCheck = now;

  bool cur = digitalRead(BUTTON_PIN);
  static uint32_t pressStart = 0;

  if (lastButtonState == HIGH && cur == LOW) {
    pressStart = now;
  } else if (lastButtonState == LOW && cur == HIGH) {
    uint32_t dt = now - pressStart;
    if (dt > 5000) {
      ESP.restart();
    } else {
      g_state.wifiMode = !g_state.wifiMode;
      tftShowModePopup(g_state.wifiMode ? "Mode: WiFi" : "Mode: USB");
    }
  }

  lastButtonState = cur;
}

// ---------- Warnings ----------
void handleWarnings() {
  bool warn = false;
  if (g_state.rt.knock > 100.0f) {
    warn = true;
  }
  digitalWrite(WARN_LED_PIN, warn ? HIGH : LOW);
}

// ---------- Bridge PFC <-> PC ----------
void handleBridge() {
  while (PFC.available()) {
    uint8_t b = PFC.read();
    pfcFeedFromPfc(b);

    if (g_state.wifiMode) {
      if (tcpClient && tcpClient.connected()) {
        tcpClient.write(&b, 1);
      }
    } else {
      Serial.write(&b, 1);
    }
  }

  if (g_state.wifiMode) {
    if (!tcpClient || !tcpClient.connected()) {
      WiFiClient c = tcpBridge.available();
      if (c) {
        tcpClient.stop();
        tcpClient = c;
      }
    }
    if (tcpClient && tcpClient.connected()) {
      while (tcpClient.available()) {
        uint8_t b = tcpClient.read();
        PFC.write(&b, 1);
      }
    }
  } else {
    while (Serial.available()) {
      uint8_t b = Serial.read();
      PFC.write(&b, 1);
    }
  }
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(WARN_LED_PIN, OUTPUT);
  digitalWrite(WARN_LED_PIN, LOW);

  PFC.begin(PFC_BAUD, SERIAL_8N1, PFC_RX_PIN, PFC_TX_PIN);
  pfcInit();

  setupWiFiAP();

  if (MDNS.begin(MDNS_NAME)) {
    Serial.println("mDNS: http://apexsync.local");
  } else {
    Serial.println("mDNS start FAILED");
  }

  prefsMain.begin(PREF_NS_MAIN, false);
  g_state.loggingEnabled = prefsMain.getBool("log_en", false);
  g_state.logIntervalMs  = prefsMain.getULong("log_iv", LOG_INTERVAL_DEFAULT);

  sdInit();
  tftInit();
  webInit();
  tcpBridge.begin();

  g_state.wifiMode   = true;
  g_state.pureBridge = false;
}

// ---------- Loop ----------
void loop() {
  handleButton();
  handleBridge();
  handleWarnings();

  sdTick();
  tftUpdate();
  webHandleClient();
}
