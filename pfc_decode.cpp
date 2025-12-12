#include "pfc_decode.h"

static uint8_t  pktBuf[256];
static uint8_t  pktLen = 0;
static uint8_t  pktNeed = 0;
static bool     haveId = false;
static uint8_t  curId  = 0;

static uint8_t be8(const uint8_t* d) { return d[0]; }
static uint16_t be16(const uint8_t* d) { return (uint16_t(d[0]) << 8) | d[1]; }

static float shortFloat(uint16_t w) {
  return (float(w)*4.0f)/1000.0f;
}
static float byteTemp(uint8_t b) {
  return float(int(b) - 80);
}
static float shortTemp(uint16_t w) {
  return float(int(w) - 80);
}
static float byteDegrees(uint8_t b) {
  return float(int(b) - 25);
}
static float shortDegrees(uint16_t w) {
  return float(int(w) - 25);
}

static void decodePacket_DA(const uint8_t* d, uint8_t len) {
  if (len < 20) return;
  uint16_t inj10  = be16(d+0);
  uint16_t iglRaw = be16(d+2);
  uint16_t igtRaw = be16(d+4);
  uint16_t rpm    = be16(d+6);
  uint16_t kph    = be16(d+8);
  uint16_t boost  = be16(d+10);
  uint16_t knock  = be16(d+12);
  uint16_t wtr    = be16(d+14);
  uint16_t air    = be16(d+16);
  uint16_t batt10 = be16(d+18);

  g_state.rt.injDuty   = float(inj10)/10.0f;
  g_state.rt.igLead    = shortDegrees(iglRaw);
  g_state.rt.igTrail   = shortDegrees(igtRaw);
  g_state.rt.rpm       = rpm;
  g_state.rt.kph       = kph;
  g_state.rt.boostRaw  = float(boost);
  g_state.rt.knock     = float(knock);
  g_state.rt.waterTemp = shortTemp(wtr);
  g_state.rt.airTemp   = shortTemp(air);
  g_state.rt.battV     = float(batt10)/10.0f;
}

static void decodePacket_DE(const uint8_t* d, uint8_t len) {
  if (len < 18) return;
  g_state.rt.pim   = float(be16(d+0))/100.0f;
  g_state.rt.tps1  = float(be16(d+2))/100.0f;
  g_state.rt.tps2  = float(be16(d+4))/100.0f;
  g_state.rt.vmop  = float(be16(d+6))/100.0f;
  g_state.rt.waterTemp = float(be16(d+8))/100.0f;
  g_state.rt.airTemp   = float(be16(d+10))/100.0f;
  g_state.rt.fuel      = float(be16(d+12))/100.0f;
  g_state.rt.o2        = float(be16(d+14))/100.0f;

  uint16_t fl = be16(d+16);
  auto &f = g_state.rt.flags;
  f.STR = fl & 0x0001;
  f.AC  = fl & 0x0002;
  f.PWS = fl & 0x0004;
  f.NTR = fl & 0x0008;
  f.CLT = fl & 0x0010;
  f.STP = fl & 0x0020;
  f.CAT = fl & 0x0040;
  f.ELD = fl & 0x0080;
  f.HWL = fl & 0x0100;
  f.FPD = fl & 0x0200;
  f.FPR = fl & 0x0400;
  f.APR = fl & 0x0800;
  f.PAC = fl & 0x1000;
  f.CCN = fl & 0x2000;
  f.TCN = fl & 0x4000;
  f.PRC = fl & 0x8000;
}

static void decodePacket_F0(const uint8_t* d, uint8_t len) {
  if (len < 26) return;
  uint16_t rpm      = be16(d+0);
  uint16_t pimRaw   = be16(d+2);
  uint16_t pimV1000 = be16(d+4);
  uint16_t tpsV1000 = be16(d+6);
  uint16_t injFPw   = be16(d+8);
  uint8_t  iglB     = be8(d+11);
  uint8_t  igtB     = be8(d+12);
  uint8_t  fuelTB   = be8(d+13);
  uint8_t  wtrB     = be8(d+17);
  uint8_t  airB     = be8(d+18);
  uint8_t  knockB   = be8(d+19);
  uint8_t  batt10   = be8(d+20);
  uint16_t kph      = be16(d+21);
  uint8_t  o2B      = be8(d+25);
  uint16_t injFSw   = (len >= 29) ? be16(d+27) : 0;

  g_state.rt.rpm        = rpm;
  g_state.rt.pim        = float(pimRaw);
  g_state.rt.pimV       = float(pimV1000)/1000.0f;
  g_state.rt.tpsV       = float(tpsV1000)/1000.0f;
  g_state.rt.injFP_ms   = shortFloat(injFPw);
  g_state.rt.injFS_ms   = shortFloat(injFSw);
  g_state.rt.igLead     = byteDegrees(iglB);
  g_state.rt.igTrail    = byteDegrees(igtB);
  g_state.rt.fuelTemp   = byteTemp(fuelTB);
  g_state.rt.waterTemp  = byteTemp(wtrB);
  g_state.rt.airTemp    = byteTemp(airB);
  g_state.rt.knock      = float(knockB);
  g_state.rt.battV      = float(batt10)/10.0f;
  g_state.rt.kph        = kph;
  g_state.rt.o2         = float(o2B)/255.0f;
}

static void handlePacket(uint8_t id, const uint8_t* data, uint8_t len) {
  switch (id) {
    case 0xDA: decodePacket_DA(data, len); break;
    case 0xDE: decodePacket_DE(data, len); break;
    case 0xF0: decodePacket_F0(data, len); break;
    default: break;
  }
}

void pfcInit() {
  haveId = false;
  pktLen = 0;
  pktNeed = 0;
  curId = 0;
}

void pfcFeedFromPfc(uint8_t b) {
  if (!haveId) {
    curId = b;
    haveId = true;
    pktLen = 0;
    pktNeed = 0;
    return;
  }

  if (pktLen == 0) {
    pktNeed = b;            // size
    pktBuf[pktLen++] = b;
    return;
  }

  if (pktLen < pktNeed) {
    pktBuf[pktLen++] = b;
  }

  if (pktLen >= pktNeed) {
    uint8_t size = pktBuf[0];
    uint8_t dataLen = (size >= 2) ? (size - 2) : 0;
    uint8_t checksum = pktBuf[size-1];

    uint8_t sum = 0xFF;
    sum -= curId;
    sum -= size;
    for (uint8_t i=0;i<dataLen;i++) sum -= pktBuf[1+i];

    if (sum == checksum) {
      handlePacket(curId, &pktBuf[1], dataLen);
    }
    haveId = false;
    pktLen = 0;
    pktNeed = 0;
  }
}
