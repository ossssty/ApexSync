#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "config.h"
#include "data_model.h"
#include "tft_ui.h"

extern ApexState g_state;

// TFT использует те же пины SPI, что SD
static Adafruit_ST7735 tft(TFT_CS_PIN, TFT_DC_PIN, TFT_RST_PIN);

static uint32_t lastTftUpdate = 0;
static bool popupActive = false;
static String popupText;
static uint32_t popupUntil = 0;

void tftInit() {
  SPI.begin(TFT_SCLK_PIN, SD_MISO_PIN, TFT_MOSI_PIN);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1); // горизонтально
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextWrap(false);

  tft.setCursor(5, 5);
  tft.setTextColor(ST77XX_MAGENTA);
  tft.setTextSize(1);
  tft.print("ApexSync");
}

void tftShowModePopup(const char* msg) {
  popupText = msg;
  popupActive = true;
  popupUntil = millis() + 1500;
}

static void drawPopup() {
  tft.fillRect(0, 140, 160, 20, ST77XX_BLACK);
  tft.drawRect(0, 140, 160, 20, ST77XX_MAGENTA);
  tft.setCursor(4, 145);
  tft.setTextColor(ST77XX_MAGENTA);
  tft.setTextSize(1);
  tft.print(popupText);
}

void tftUpdate() {
  uint32_t now = millis();
  if (now - lastTftUpdate < 200) return;
  lastTftUpdate = now;

  if (popupActive && (int32_t)(popupUntil - now) <= 0) {
    popupActive = false;
    tft.fillRect(0, 140, 160, 20, ST77XX_BLACK);
  }

  tft.fillRect(0, 20, 160, 110, ST77XX_BLACK);

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);

  int y = 22;
  tft.setCursor(2, y);  tft.print("RPM: ");  tft.print(g_state.rt.rpm);       y += 10;
  tft.setCursor(2, y);  tft.print("Knk: ");  tft.print((int)g_state.rt.knock);y += 10;
  tft.setCursor(2, y);  tft.print("IGL: ");  tft.print(g_state.rt.igLead);    y += 10;
  tft.setCursor(2, y);  tft.print("IGT: ");  tft.print(g_state.rt.igTrail);   y += 10;
  tft.setCursor(2, y);  tft.print("Air: ");  tft.print(g_state.rt.airTemp);   y += 10;
  tft.setCursor(2, y);  tft.print("Wtr: ");  tft.print(g_state.rt.waterTemp); y += 10;
  tft.setCursor(2, y);  tft.print("Mode: "); tft.print(g_state.wifiMode ? "WiFi":"USB"); y += 10;
  tft.setCursor(2, y);  tft.print("Log: ");  tft.print(g_state.loggingEnabled ? "ON":"OFF"); y += 10;

  if (popupActive) drawPopup();
}
