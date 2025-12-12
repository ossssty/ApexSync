#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <SD.h>
#include <Preferences.h>

#include "config.h"
#include "data_model.h"

extern ApexState g_state;

// Инициализация SD и логгера
bool sdInit();

// Вызывать в loop() — ведёт запись логов по таймеру, если loggingEnabled
void sdTick();

// Список логов -> HTML <tr>...</tr>, дописывается в htmlOut
void sdListFilesHTML(String& htmlOut);

// Отправка файла по WiFiClient (HTTP download)
bool sdSendFile(WiFiClient& client, const String& fileName);

// Удаление файла
void sdDeleteFile(const String& fileName);
