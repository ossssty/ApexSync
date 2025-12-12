#include "sd_logger.h"

static bool      s_sdOK       = false;
static File      s_logFile;
static bool      s_isLogging  = false;
static uint32_t  s_lastLogMs  = 0;
static uint32_t  s_logIndex   = 0;

static Preferences s_logPrefs;

static String makeLogName(uint32_t idx) {
  char buf[48];
  snprintf(buf, sizeof(buf), "%s/log%05lu.csv", LOG_DIR, (unsigned long)idx);
  return String(buf);
}

static void ensureLogDir() {
  if (!SD.exists(LOG_DIR)) {
    SD.mkdir(LOG_DIR);
  }
}

static void closeLogFile() {
  if (s_logFile) {
    s_logFile.flush();
    s_logFile.close();
  }
}

static void rotateOldLogs() {
  if (s_logIndex <= MAX_LOG_FILES) return;
  uint32_t oldIdx = s_logIndex - MAX_LOG_FILES;
  String oldName = makeLogName(oldIdx);
  if (SD.exists(oldName)) {
    SD.remove(oldName);
  }
}

static bool openNewLogFile() {
  closeLogFile();
  ensureLogDir();

  s_logIndex++;
  s_logPrefs.putULong("idx", s_logIndex);

  rotateOldLogs();

  String fn = makeLogName(s_logIndex);
  s_logFile = SD.open(fn, FILE_WRITE);
  if (!s_logFile) return false;

  s_logFile.println(
    "ms,rpm,kph,boost_raw,knock,water_temp,air_temp,fuel_temp,"
    "batt_v,inj_duty,ig_lead,ig_trail,pim,pim_v,tps1,tps2,"
    "tps_v,vmop,fuel,o2,injFP_ms,injFS_ms"
  );
  s_logFile.flush();
  return true;
}

static void writeLogLine() {
  if (!s_logFile) {
    if (!openNewLogFile()) return;
  }

  uint32_t now = millis();
  const auto &rt = g_state.rt;

  s_logFile.print(now); s_logFile.print(',');
  s_logFile.print(rt.rpm); s_logFile.print(',');
  s_logFile.print(rt.kph); s_logFile.print(',');
  s_logFile.print(rt.boostRaw); s_logFile.print(',');
  s_logFile.print(rt.knock); s_logFile.print(',');
  s_logFile.print(rt.waterTemp); s_logFile.print(',');
  s_logFile.print(rt.airTemp); s_logFile.print(',');
  s_logFile.print(rt.fuelTemp); s_logFile.print(',');
  s_logFile.print(rt.battV); s_logFile.print(',');
  s_logFile.print(rt.injDuty); s_logFile.print(',');
  s_logFile.print(rt.igLead); s_logFile.print(',');
  s_logFile.print(rt.igTrail); s_logFile.print(',');
  s_logFile.print(rt.pim); s_logFile.print(',');
  s_logFile.print(rt.pimV); s_logFile.print(',');
  s_logFile.print(rt.tps1); s_logFile.print(',');
  s_logFile.print(rt.tps2); s_logFile.print(',');
  s_logFile.print(rt.tpsV); s_logFile.print(',');
  s_logFile.print(rt.vmop); s_logFile.print(',');
  s_logFile.print(rt.fuel); s_logFile.print(',');
  s_logFile.print(rt.o2); s_logFile.print(',');
  s_logFile.print(rt.injFP_ms); s_logFile.print(',');
  s_logFile.print(rt.injFS_ms);
  s_logFile.println();

  if ((now - s_lastLogMs) > (g_state.logIntervalMs * 5)) {
    s_logFile.flush();
  }

  s_lastLogMs = now;
}

bool sdInit() {
  s_sdOK = false;

  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("[SD] init failed");
    return false;
  }

  ensureLogDir();

  s_logPrefs.begin(PREF_NS_LOGS, false);
  s_logIndex = s_logPrefs.getULong("idx", 0);

  s_lastLogMs  = 0;
  s_isLogging  = false;
  s_sdOK       = true;

  Serial.println("[SD] init OK");
  return true;
}

void sdTick() {
  if (!s_sdOK) return;

  if (!g_state.loggingEnabled) {
    if (s_isLogging) {
      closeLogFile();
      s_isLogging = false;
    }
    return;
  }

  if (!s_isLogging) {
    if (!openNewLogFile()) {
      Serial.println("[SD] cannot open new log file");
      s_sdOK = false;
      return;
    }
    s_isLogging = true;
    s_lastLogMs = 0;
  }

  uint32_t now = millis();
  if (now - s_lastLogMs >= g_state.logIntervalMs) {
    writeLogLine();
  }
}

void sdListFilesHTML(String& htmlOut) {
  if (!s_sdOK) {
    htmlOut += "<tr><td>SD not initialized</td><td></td></tr>";
    return;
  }

  File dir = SD.open(LOG_DIR);
  if (!dir) {
    htmlOut += "<tr><td>No log directory</td><td></td></tr>";
    return;
  }

  File f;
  while ( (f = dir.openNextFile()) ) {
    if (f.isDirectory()) {
      f.close();
      continue;
    }
    String name = f.name();
    f.close();

    htmlOut += "<tr><td>";
    htmlOut += name;
    htmlOut += "</td><td>";

    htmlOut += "<a class='btn' href='/download?file=";
    htmlOut += name;
    htmlOut += "'>Download</a> ";

    htmlOut += "<a class='btn' href='/delete?file=";
    htmlOut += name;
    htmlOut += "' onclick=\"return confirm('Delete ";
    htmlOut += name;
    htmlOut += "?');\">Delete</a>";

    htmlOut += "</td></tr>";
  }
  dir.close();
}

bool sdSendFile(WiFiClient& client, const String& fileName) {
  if (!s_sdOK) return false;

  String path;
  if (fileName.startsWith("/")) path = fileName;
  else {
    path = LOG_DIR;
    path += "/";
    path += fileName;
  }

  File f = SD.open(path, FILE_READ);
  if (!f) {
    Serial.print("[SD] cannot open: ");
    Serial.println(path);
    return false;
  }

  uint8_t buf[512];
  while (true) {
    size_t n = f.read(buf, sizeof(buf));
    if (n == 0) break;
    client.write(buf, n);
  }

  f.close();
  return true;
}

void sdDeleteFile(const String& fileName) {
  if (!s_sdOK) return;

  String path;
  if (fileName.startsWith("/")) path = fileName;
  else {
    path = LOG_DIR;
    path += "/";
    path += fileName;
  }

  if (SD.exists(path)) {
    SD.remove(path);
  }
}
