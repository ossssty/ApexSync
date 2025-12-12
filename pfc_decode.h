#pragma once
#include <Arduino.h>
#include "data_model.h"

// Инициализация внутренних переменных декодера
void pfcInit();

// Кормим байты, приходящие с PFC (из UART)
void pfcFeedFromPfc(uint8_t b);
