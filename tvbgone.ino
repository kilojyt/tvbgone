const int irPin = 4;    // Плюс ИК-светодиода (GPIO 4)
const int btnPin = 9;   // Встроенная кнопка BOOT на плате (GPIO 9)
const int ledPin = 8;   // Встроенный синий светодиод на плате

// Поддерживаемые ИК-протоколы
enum Protocol {
  PROTO_NEC,
  PROTO_SAMSUNG,
  PROTO_SONY12,
  PROTO_SONY15,
  PROTO_RC5
};

struct IRDevice {
  const char* name;
  Protocol proto;
  uint32_t code;
  bool isProjector; // Двойной импульс для подтверждения выключения
};

// Максимальная база уникальных кодов (80+ команд)
const IRDevice devices[] = {
  // === ПРОЕКТОРЫ (с двойным импульсом) ===
  {"InFocus Main",          PROTO_NEC,     0x83F417E8, true},
  {"InFocus Alt",           PROTO_NEC,     0xC12F8877, true},
  {"Epson NEC",             PROTO_NEC,     0xC1AA09F6, true},
  {"BenQ Main",             PROTO_NEC,     0x000C40BF, true},
  {"BenQ Alt",              PROTO_NEC,     0xC12F08F7, true},
  {"Optoma Main",           PROTO_NEC,     0x32CD817E, true},
  {"Optoma Alt",            PROTO_NEC,     0x4CB3817E, true},
  {"ViewSonic",             PROTO_NEC,     0x83F403FC, true},
  {"Acer Main",             PROTO_NEC,     0x10C8E11E, true},
  {"Acer Alt",              PROTO_NEC,     0x10C811EE, true},
  {"NEC Projector",         PROTO_NEC,     0x18E710EF, true},
  {"Casio Projector",       PROTO_NEC,     0x4CB340BF, true},
  {"Christie / Digital",    PROTO_NEC,     0x83F430CF, true},
  {"Canon Projector",       PROTO_NEC,     0x20DF10EF, true},
  {"Sony Projector",        PROTO_SONY15,  0x540A,     true},
  {"Xiaomi / Wanbo / XGIMI",PROTO_NEC,     0x20DF10EF, true},
  {"Everycom / TouYinger",  PROTO_NEC,     0x00FF00FF, true},
  {"Thundeal / AUN",        PROTO_NEC,     0x00FFA25D, true},

  // === SONY (Протокол SIRC 12/15 бит) ===
  {"Sony Bravia (Main)",    PROTO_SONY12,  0xA90,      false},
  {"Sony TV (Alt 15-bit)",  PROTO_SONY15,  0x2A90,     false},
  {"Sony Discrete Off",     PROTO_SONY12,  0xF50,      false},

  // === PHILIPS (Протокол RC5 + современные NEC) ===
  {"Philips Classic (RC5)", PROTO_RC5,     0x0C,       false},
  {"Philips Alt (RC5)",     PROTO_RC5,     0x80C,      false},
  {"Philips Modern (NEC)",  PROTO_NEC,     0x1CE348B7, false},

  // === SAMSUNG (Протокол Samsung32) ===
  {"Samsung TV (Main)",     PROTO_SAMSUNG, 0xE0E040BF, false},
  {"Samsung Discrete Off",  PROTO_SAMSUNG, 0xE0E019E6, false},
  {"Samsung Smart / Frame", PROTO_SAMSUNG, 0xE0E09966, false},
  {"Samsung Monitor",       PROTO_SAMSUNG, 0xE0E040BF, false},

  // === LG (Протокол NEC) ===
  {"LG TV (Main)",          PROTO_NEC,     0x20DF10EF, false},
  {"LG Discrete Off",       PROTO_NEC,     0x20DFA35C, false},
  {"LG Monitor / Signage",  PROTO_NEC,     0x20DF23DC, false},

  // === КРУПНЫЕ МИРОВЫЕ БРЕНДЫ ===
  {"Hisense / Vidaa Main",  PROTO_NEC,     0x00FDB04F, false},
  {"Hisense Alt",           PROTO_NEC,     0xFDB04F,   false},
  {"TCL / Thomson Main",    PROTO_NEC,     0xF00F08F7, false},
  {"TCL / Roku TV",         PROTO_NEC,     0x57E3E817, false},
  {"Xiaomi Mi TV / Redmi",  PROTO_NEC,     0x20DF10EF, false},
  {"Xiaomi PatchWall Alt",  PROTO_NEC,     0x00FF00FF, false},
  {"Haier Main",            PROTO_NEC,     0x40BF48B7, false},
  {"Haier Alt",             PROTO_NEC,     0x00FF00FF, false},
  {"Toshiba Main",          PROTO_NEC,     0x02FD48B7, false},
  {"Toshiba Regza Alt",     PROTO_NEC,     0x40BF12ED, false},
  {"Hitachi Main",          PROTO_NEC,     0x50AF3EC1, false},
  {"Hitachi Alt",           PROTO_NEC,     0x00DF0CF3, false},
  {"Sharp Aquos NEC",       PROTO_NEC,     0x1CE348B7, false},
  {"Sharp Alt",             PROTO_NEC,     0x40BF48B7, false},
  {"JVC Main",              PROTO_NEC,     0x00FDB04F, false},
  {"JVC Alt",               PROTO_NEC,     0xC53A19E6, false},
  {"Pioneer Plasma/TV",     PROTO_NEC,     0xA55A38C7, false},
  {"Sanyo",                 PROTO_NEC,     0x1CE348B7, false},
  {"Grundig / Beko / Arcelik",PROTO_NEC,   0x02FD48B7, false},
  {"Vestel / Telefunken",   PROTO_NEC,     0x1CE348B7, false},
  {"Loewe / Metz",          PROTO_RC5,     0x0C,       false},
  {"Vizio",                 PROTO_NEC,     0x20DF10EF, false},
  {"Insignia / Dynex",      PROTO_NEC,     0x61A0F00F, false},
  {"Element / Westinghouse",PROTO_NEC,     0x00FF00FF, false},
  {"Magnavox / Funai",      PROTO_NEC,     0x00FD00FF, false},
  {"Emerson / Sylvania",    PROTO_NEC,     0x00FD00FF, false},

  // === БРЕНДЫ СНГ, РФ И УНИВЕРСАЛЬНЫЕ КИТАЙСКИЕ ШАССИ ===
  {"China Universal 1 (DEXP/DNS/BBK)",      PROTO_NEC, 0x00FF00FF, false},
  {"China Universal 2 (Supra/Mystery)",     PROTO_NEC, 0x00FF48B7, false},
  {"China Universal 3 (Harper/Vekta)",      PROTO_NEC, 0x00FFA25D, false},
  {"China Universal 4 (Erisson/Rolsen)",    PROTO_NEC, 0x00FF02FD, false},
  {"China Universal 5 (Starwind/Novex)",    PROTO_NEC, 0x00FE50AF, false},
  {"China Universal 6 (Econ/GoldStar)",     PROTO_NEC, 0x00FF807F, false},
  {"China Universal 7 (Shivaki/Akai)",      PROTO_NEC, 0x00FF12ED, false},
  {"China Universal 8 (Rubin/Polar)",       PROTO_NEC, 0x00DF0CF3, false},
  {"China Universal 9 (Hyundai/Hartens)",   PROTO_NEC, 0x1CE348B7, false},
  {"China Universal 10 (Fusion/Irbis)",     PROTO_NEC, 0x00FF50AF, false},
  {"Skyworth / Coocaa / Metz Blue",         PROTO_NEC, 0x0E0E00FF, false},
  {"Konka / Changhong",                     PROTO_NEC, 0x00FF02FD, false},
  {"Kivi / Asano / Prestigio",              PROTO_NEC, 0x00FF00FF, false},
  {"Yandex TV / Sber TV",                   PROTO_NEC, 0x20DF10EF, false},
  {"Horizont / Витязь",                     PROTO_NEC, 0x1CE348B7, false},
  {"Daewoo",                                PROTO_NEC, 0x20DF10EF, false},
  {"Supra / Mystery Alt",                   PROTO_NEC, 0x40BF48B7, false},
  {"BBK Alt",                               PROTO_NEC, 0x00FF629D, false},
  {"DEXP Alt",                              PROTO_NEC, 0x00FF48B7, false},

  // === МОНИТОРЫ С ИК-ПУЛЬТОМ И ТВ-ПРИСТАВКИ ===
  {"Acer / ASUS / BenQ Monitor",            PROTO_NEC, 0x00FF00FF, false},
  {"Xiaomi TV Box / Stick (IR)",            PROTO_NEC, 0x20DF10EF, false},
  {"Rostelecom / Wink Box",                 PROTO_NEC, 0x00FF00FF, false},
  {"Tricolor / MTS Box",                    PROTO_NEC, 0x00FF48B7, false}
};

const int numDevices = sizeof(devices) / sizeof(devices[0]);

// Генерация несущей частоты 38 кГц
void pulseIR(long microsecs) {
  while (microsecs > 0) {
    digitalWrite(irPin, HIGH);
    delayMicroseconds(13);
    digitalWrite(irPin, LOW);
    delayMicroseconds(13);
    microsecs -= 26;
  }
}

// Протокол NEC и Samsung
void sendNEC(uint32_t data, bool isSamsung) {
  if (isSamsung) {
    pulseIR(4500); delayMicroseconds(4500);
  } else {
    pulseIR(9000); delayMicroseconds(4500);
  }
  for (int i = 31; i >= 0; i--) {
    pulseIR(560);
    if (data & (1UL << i)) {
      delayMicroseconds(1690);
    } else {
      delayMicroseconds(560);
    }
  }
  pulseIR(560);
}

// Протокол Sony SIRC (12 или 15 бит, передача с младшего бита)
void sendSony(uint32_t data, int nbits) {
  for (int r = 0; r < 3; r++) { // Sony требует 3 повтора подряд
    pulseIR(2400);
    delayMicroseconds(600);
    for (int i = 0; i < nbits; i++) {
      if (data & (1UL << i)) {
        pulseIR(1200);
      } else {
        pulseIR(600);
      }
      delayMicroseconds(600);
    }
    delay(25);
  }
}

// Протокол Philips RC5 (Манчестерское кодирование, 14 бит)
void sendRC5(uint32_t data) {
  // Стандартный пакет RC5 (2 стартовых бита = 1)
  uint16_t frame = 0x3000 | (data & 0x0FFF);
  for (int i = 13; i >= 0; i--) {
    if (frame & (1 << i)) {
      delayMicroseconds(889);
      pulseIR(889);
    } else {
      pulseIR(889);
      delayMicroseconds(889);
    }
  }
}

// Универсальный диспетчер отправки
void sendCode(const IRDevice& dev) {
  switch (dev.proto) {
    case PROTO_NEC:
      sendNEC(dev.code, false);
      break;
    case PROTO_SAMSUNG:
      sendNEC(dev.code, true);
      break;
    case PROTO_SONY12:
      sendSony(dev.code, 12);
      break;
    case PROTO_SONY15:
      sendSony(dev.code, 15);
      break;
    case PROTO_RC5:
      sendRC5(dev.code);
      break;
  }
}

void setup() {
  pinMode(irPin, OUTPUT);
  pinMode(btnPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, HIGH); // Выключаем встроенный диод
}

void loop() {
  if (digitalRead(btnPin) == LOW) {
    digitalWrite(ledPin, LOW); // Включаем синий индикатор

    for (int i = 0; i < numDevices; i++) {
      sendCode(devices[i]);
      
      // Если это проектор — шлем подтверждающий импульс
      if (devices[i].isProjector) {
        delay(400);
        sendCode(devices[i]);
      }
      
      delay(110); // Оптимальная пауза между командами
    }

    digitalWrite(ledPin, HIGH); // Гасим индикатор
    delay(500);
  }
}
