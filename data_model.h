#pragma once
#include <Arduino.h>

struct PfcFlags {
  bool STR=false, AC=false, PWS=false, NTR=false;
  bool CLT=false, STP=false, CAT=false, ELD=false;
  bool HWL=false, FPD=false, FPR=false, APR=false;
  bool PAC=false, CCN=false, TCN=false, PRC=false;
};

struct PfcRealtime {
  float injDuty = 0.0f;
  float igLead  = 0.0f;
  float igTrail = 0.0f;
  uint16_t rpm  = 0;
  uint16_t kph  = 0;
  float boostRaw = 0.0f;
  float knock   = 0.0f;

  float waterTemp = 0.0f;
  float airTemp   = 0.0f;
  float fuelTemp  = 0.0f;

  float battV     = 0.0f;

  float pim    = 0.0f;
  float pimV   = 0.0f;
  float tps1   = 0.0f;
  float tps2   = 0.0f;
  float tpsV   = 0.0f;
  float vmop   = 0.0f;
  float fuel   = 0.0f;
  float o2     = 0.0f;

  float injFP_ms = 0.0f;
  float injFS_ms = 0.0f;

  PfcFlags flags;
};

struct GraphConfig {
  bool rpm   = true;
  bool boost = true;
  bool knock = true;
  bool air   = true;
  bool water = true;
};

struct WarnItem {
  bool enabled = false;
  float minVal = -1e9;
  float maxVal =  1e9;
};

struct WarnConfig {
  WarnItem knock;
  WarnItem waterTemp;
  WarnItem airTemp;
  WarnItem battV;
  WarnItem rpm;
};

struct ApexState {
  PfcRealtime rt;
  GraphConfig graphs;
  WarnConfig  warns;

  // Логирование: по умолчанию выключено, интервал 200 мс.
  bool     loggingEnabled = false;
  uint32_t logIntervalMs  = 200;

  bool pureBridge  = false;
  bool wifiMode    = true; // true = WiFi мост, false = USB
};

extern ApexState g_state;
