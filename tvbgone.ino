const int irPin = 4;    // Плюс ИК-светодиода (GPIO 4)
const int btnPin = 9;   // Встроенная кнопка BOOT на плате (GPIO 9)
const int ledPin = 8;   // Встроенный синий светодиод на плате

// Структура для удобного хранения базы устройств
struct IRDevice {
  const char* name;
  uint32_t code;
  bool isSamsung;
  bool isProjector; // Проекторам обычно нужен двойной сигнал для выключения
};

// Расширенная база телевизоров и проекторов (протокол NEC / Samsung)
const IRDevice devices[] = {
  // --- ПРОЕКТОРЫ ---
  {"InFocus (Main)",        0x83F417E8, false, true},
  {"InFocus (Alt)",         0xC12F8877, false, true},
  {"Epson (NEC Alt)",       0xC1AA09F6, false, true},
  {"BenQ (Main)",           0x000C40BF, false, true},
  {"BenQ (Alt)",            0xC12F08F7, false, true},
  {"Optoma (Main)",         0x32CD817E, false, true},
  {"Optoma (Alt)",          0x4CB3817E, false, true},
  {"ViewSonic",             0x83F403FC, false, true},
  {"Acer (Main)",           0x10C8E11E, false, true},
  {"Acer (Alt)",            0x10C811EE, false, true},
  {"NEC Projector",         0x18E710EF, false, true},
  {"Vivitek",               0x83F417E8, false, true},
  {"Xiaomi / Wanbo Proj",   0x20DF10EF, false, true},

  // --- ТЕЛЕВИЗОРЫ (МИРОВЫЕ БРЕНДЫ) ---
  {"Samsung (Main)",        0xE0E040BF, true,  false},
  {"Samsung (Alt)",         0xE0E019E6, true,  false},
  {"LG (Main)",             0x20DF10EF, false, false},
  {"LG (Alt)",              0x20DFA35C, false, false},
  {"Toshiba (Main)",        0x02FD48B7, false, false},
  {"Toshiba (Alt)",         0x2FD48B7,  false, false},
  {"Hisense (Main)",        0x00FDB04F, false, false},
  {"Hisense (Alt)",         0xFDB04F,   false, false},
  {"TCL / Thomson",         0xF00F08F7, false, false},
  {"Xiaomi / Mi TV",        0x20DF10EF, false, false}, // Часто дублирует LG или NEC
  {"Haier (Main)",          0x00FF00FF, false, false},
  {"Haier (Alt)",           0x40BF48B7, false, false},
  {"Hitachi (Main)",        0x50AF3EC1, false, false},
  {"Hitachi (Alt)",         0x00DF0CF3, false, false},
  {"Sharp (NEC chassis)",   0x1CE348B7, false, false},
  {"Philips (NEC chassis)", 0x1CE348B7, false, false},
  {"JVC (NEC chassis)",     0x00FDB04F, false, false},
  {"Pioneer",               0xA55A38C7, false, false},
  {"Sanyo",                 0x1CE348B7, false, false},
  {"Grundig / Beko",        0x02FD48B7, false, false},
  {"Vestel / Telefunken",   0x1CE348B7, false, false},

  // --- СНГ, КИТАЙ И БЮДЖЕТНЫЕ БРЕНДЫ ---
  {"Universal China 1 (DEXP/DNS/BBK)", 0x00FF00FF, false, false},
  {"Universal China 2 (Supra/Mystery)",0x00FF48B7, false, false},
  {"Universal China 3 (Harper/Vekta)", 0x00FFA25D, false, false},
  {"Yandex TV / Sber",      0x20DF10EF, false, false},
  {"Hartens / Hyundai",     0x1CE348B7, false, false},
  {"Starwind / Novex",      0x00FE50AF, false, false},
  {"Polar / Rubin",         0x00DF0CF3, false, false},
  {"Horizont / Витязь",     0x1CE348B7, false, false},
  {"Skyworth / Coocaa",     0x0E0E00FF, false, false},
  {"Konka / Changhong",     0x00FF02FD, false, false}
};

const int numDevices = sizeof(devices) / sizeof(devices[0]);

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

    for (int i = 0; i < numDevices; i++) {
      sendNEC(devices[i].code, devices[i].isSamsung);
      
      // Если это проектор, шлем второй сигнал через 400 мс для подтверждения
      if (devices[i].isProjector) {
        delay(400);
        sendNEC(devices[i].code, devices[i].isSamsung);
      }
      
      delay(150); // Пауза перед следующим устройством
    }

    digitalWrite(ledPin, HIGH); // Гасим индикатор
    delay(500); // Защита от дребезга контактов
  }
}
