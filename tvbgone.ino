const int irPin = 4;      // Плюс ИК-светодиода (GPIO 4)
const int btnPin = 9;     // Встроенная кнопка BOOT на плате (GPIO 9)
const int ledPin = 8;     // Встроенный синий светодиод на плате

void pulseIR(long microsecs) {
  while (microsecs > 0) {
    digitalWrite(irPin, HIGH);
    delayMicroseconds(13);
    digitalWrite(irPin, LOW);
    delayMicroseconds(13);
    microsecs -= 26;
  }
}

void sendNEC(uint32_t data, bool isSamsung = false) {
  if (isSamsung) {
    pulseIR(4500); delayMicroseconds(4500);
  } else {
    pulseIR(9000); delayMicroseconds(4500);
  }
  for (int i = 31; i >= 0; i--) {
    pulseIR(560);
    if ((data >> i) & 1) delayMicroseconds(1690);
    else delayMicroseconds(560);
  }
  pulseIR(560);
}

void sendSony(uint16_t data) {
  for (int r = 0; r < 3; r++) {
    pulseIR(2400); delayMicroseconds(600);
    for (int i = 11; i >= 0; i--) {
      if ((data >> i) & 1) pulseIR(1200);
      else pulseIR(600);
      delayMicroseconds(600);
    }
    delay(25);
  }
}

void setup() {
  pinMode(irPin, OUTPUT);
  pinMode(btnPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, HIGH);

  for (int i = 0; i < 2; i++) {
    digitalWrite(ledPin, LOW); delay(150);
    digitalWrite(ledPin, HIGH); delay(150);
  }
}

void loop() {
  if (digitalRead(btnPin) == LOW) {
    delay(50);
    if (digitalRead(btnPin) == LOW) {
      uint32_t codes[] = {
        0xE0E040BF, // Samsung
        0x20DF10EF, // LG / Toshiba
        0x00FF02FD, // DEXP / DNS / BBK / Приставки
        0x04FB4AB5, // TCL / Thomson
        0x807F02FD, // Hisense / Supra / Mystery
        0x40BF48B7, // Philips / Sharp
        0x10EF08F7, // Xiaomi / Haier
        0x83F402FD, // InFocus проекторы (Power Toggle, серия IN100/IN110 и др.)
        0x83F44EA1, // InFocus проекторы (Power Off / Standby для части моделей)
        0x83F417E8, // InFocus проекторы (альтернативный Power / IN5500)
        0x83F48778  // InFocus проекторы (дополнительный код питания)
      };

      int numCodes = sizeof(codes) / sizeof(codes[0]);

      for (int i = 0; i < numCodes; i++) {
        digitalWrite(ledPin, LOW);
        for (int r = 0; r < 3; r++) {
          sendNEC(codes[i], i == 0);
          delay(40);
        }
        digitalWrite(ledPin, HIGH);
        delay(200);
      }

      digitalWrite(ledPin, LOW);
      sendSony(0xA90);
      digitalWrite(ledPin, HIGH);
    }
  }
}
