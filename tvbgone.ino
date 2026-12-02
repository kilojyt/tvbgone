const int irPin = 4;    // Плюс ИК-светодиода (GPIO 4)
const int btnPin = 9;   // Встроенная кнопка BOOT на плате (GPIO 9)
const int ledPin = 8;   // Встроенный синий светодиод на плате

// Функция генерации несущей частоты 38 кГц вручную
void pulseIR(long microsecs) {
  while (microsecs > 0) {
    digitalWrite(irPin, HIGH);
    delayMicroseconds(13);
    digitalWrite(irPin, LOW);
    delayMicroseconds(13);
    microsecs -= 26;
  }
}

// Отправка стандартного 32-битного кода NEC
void sendNEC(uint32_t data, bool isSamsung = false) {
  if (isSamsung) {
    pulseIR(4500); delayMicroseconds(4500);
  } else {
    pulseIR(9000); delayMicroseconds(4500);
  }

  for (int i = 31; i >= 0; i--) {
    pulseIR(560);
    if (data & (1UL << i)) {
      delayMicroseconds(1690); // Логическая 1
    } else {
      delayMicroseconds(560);  // Логический 0
    }
  }
  pulseIR(560); // Стоп-бит
}

void setup() {
  pinMode(irPin, OUTPUT);
  pinMode(btnPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, HIGH); // Выключаем встроенный диод (на C3 инвертирован)
}

void loop() {
  // Проверка нажатия кнопки BOOT на плате
  if (digitalRead(btnPin) == LOW) {
    digitalWrite(ledPin, LOW); // Зажигаем синий индикатор

    // --- КОДЫ ДЛЯ ПРОЕКТОРОВ INFOCUS ---
    sendNEC(0x83F417E8, false); // InFocus Power (основной код серии IN)
    delay(400);
    sendNEC(0x83F417E8, false); // Повтор сигнала для подтверждения выключения проектора
    delay(200);
    sendNEC(0xC12F8877, false); // InFocus Power (альтернативный код для других серий)
    delay(400);
    sendNEC(0xC12F8877, false); // Повтор сигнала для подтверждения
    delay(200);

    // --- КОДЫ ДЛЯ HITACHI TV ---
    sendNEC(0x50AF3EC1, false); // Hitachi TV Power (основной NEC код)
    delay(200);
    sendNEC(0x00DF0CF3, false); // Hitachi TV Power (альтернативный код)
    delay(200);
    sendNEC(0x1CE348B7, false); // Hitachi / Vestel шасси (часто в современных моделях)
    delay(200);

    // --- ОСТАЛЬНЫЕ ПОПУЛЯРНЫЕ ТВ ---
    sendNEC(0xE0E040BF, true);  // Samsung TV Power
    delay(200);
    sendNEC(0x20DF10EF, false); // LG TV Power
    delay(200);
    sendNEC(0x00FF00FF, false); // Универсальный код (DEXP, DNS, TCL, BBK и др.)

    digitalWrite(ledPin, HIGH); // Гасим индикатор
    delay(500); // Защита от дребезга контактов
  }
}
