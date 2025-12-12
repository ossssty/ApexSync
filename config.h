#pragma once
#include <Arduino.h>

// ====== UART PowerFC ======
static const int PFC_RX_PIN   = 4;      // RX от PFC
static const int PFC_TX_PIN   = 5;      // TX к PFC
static const unsigned long PFC_BAUD = 9600;   // Apexi PowerFC

// ====== TFT ST7735 (128x160) ======
static const int TFT_CS_PIN   = 17;
static const int TFT_DC_PIN   = 22;
static const int TFT_RST_PIN  = 21;
static const int TFT_SCLK_PIN = 18;
static const int TFT_MOSI_PIN = 19;
// MISO TFT не нужен

// ====== SD-карта (SPI) ======
static const int SD_CS_PIN    = 16;     // CS SD
// SCK = 18, MOSI = 19, MISO = 23
static const int SD_MISO_PIN  = 23;

// ====== Кнопка и варнинг LED ======
static const int BUTTON_PIN   = 9;      // внешняя/дублированная BOOT
static const int WARN_LED_PIN = 13;     // светодиод для варинга

// ====== Wi-Fi AP ======
static const char* WIFI_SSID     = "ApexSync";
static const char* WIFI_PASSWORD = "apexsync";

static const uint8_t AP_IP[4]     = {15,15,15,1};
static const uint8_t AP_GW[4]     = {15,15,15,1};
static const uint8_t AP_SUBNET[4] = {255,255,255,0};

static const char* MDNS_NAME = "apexsync";

// ====== TCP мост (виртуальный COM по WiFi) ======
static const uint16_t TCP_BRIDGE_PORT = 3333;

// ====== Логирование ======
#define LOG_DIR              "/logs"
#define MAX_LOG_FILES        32
#define LOG_INTERVAL_DEFAULT 200u   // 200 ms
#define LOG_INTERVAL_MIN     50u
#define LOG_INTERVAL_MAX     2000u

// ====== Preferences ======
static const char* PREF_NS_MAIN = "apex-main";
static const char* PREF_NS_LOGS = "apex-logs";
