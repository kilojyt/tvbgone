#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include "esp_sleep.h"

const int irPin = 4;    // Плюс ИК-светодиода (GPIO 4)
const int btnPin = 9;   // Кнопка BOOT (GPIO 9)
const int ledPin = 8;   // Встроенный синий светодиод

const char* apSSID = "TV-B-Gone-Pro";
const byte DNS_PORT = 53;

WebServer server(80);
DNSServer dnsServer;

bool isRunning = false;
bool runFullMode = false;
int currentIndex = 0;
unsigned long lastActionTime = 0;
unsigned long lastActivityTime = 0;
const unsigned long SLEEP_TIMEOUT = 180000;

enum Protocol { PROTO_NEC, PROTO_SAMSUNG, PROTO_SONY12, PROTO_SONY15, PROTO_RC5 };

struct IRDevice {
  const char* name;
  Protocol proto;
  uint32_t code;
  bool isProjector;
  bool isTop;
};

const IRDevice devices[] = {
  // === ТОП-12 (БЫСТРЫЙ РЕЖИМ) ===
  {"Samsung TV (Main)",     PROTO_SAMSUNG, 0xE0E040BF, false, true},
  {"LG TV (Main)",          PROTO_NEC,     0x20DF10EF, false, true},
  {"Universal China 1",     PROTO_NEC,     0x00FF00FF, false, true},
  {"Universal China 2",     PROTO_NEC,     0x00FF48B7, false, true},
  {"Sony Bravia",           PROTO_SONY12,  0xA90,      false, true},
  {"Philips Classic (RC5)", PROTO_RC5,     0x0C,       false, true},
  {"Philips / Vestel NEC",  PROTO_NEC,     0x1CE348B7, false, true},
  {"Hisense / Vidaa",       PROTO_NEC,     0x00FDB04F, false, true},
  {"TCL / Thomson",         PROTO_NEC,     0xF00F08F7, false, true},
  {"Haier",                 PROTO_NEC,     0x40BF48B7, false, true},
  {"InFocus Projector",     PROTO_NEC,     0x83F417E8, true,  true},
  {"Epson Projector",       PROTO_NEC,     0xC1AA09F6, true,  true},

  // === ПРОЕКТОРЫ ===
  {"InFocus Alt",           PROTO_NEC,     0xC12F8877, true,  false},
  {"BenQ Main",             PROTO_NEC,     0x000C40BF, true,  false},
  {"BenQ Alt",              PROTO_NEC,     0xC12F08F7, true,  false},
  {"Optoma Main",           PROTO_NEC,     0x32CD817E, true,  false},
  {"Optoma Alt",            PROTO_NEC,     0x4CB3817E, true,  false},
  {"ViewSonic",             PROTO_NEC,     0x83F403FC, true,  false},
  {"Acer Main",             PROTO_NEC,     0x10C8E11E, true,  false},
  {"Acer Alt",              PROTO_NEC,     0x10C811EE, true,  false},
  {"NEC Projector",         PROTO_NEC,     0x18E710EF, true,  false},
  {"Casio Projector",       PROTO_NEC,     0x4CB340BF, true,  false},
  {"Sony Projector",        PROTO_SONY15,  0x540A,     true,  false},
  {"Everycom / TouYinger",  PROTO_NEC,     0x00FF00FF, true,  false},
  {"Thundeal / AUN",        PROTO_NEC,     0x00FFA25D, true,  false},

  // === ДОПОЛНИТЕЛЬНЫЕ ТВ ===
  {"Sony TV (Alt 15-bit)",  PROTO_SONY15,  0x2A90,     false, false},
  {"Sony Discrete Off",     PROTO_SONY12,  0xF50,      false, false},
  {"Philips Alt (RC5)",     PROTO_RC5,     0x80C,      false, false},
  {"Samsung Discrete Off",  PROTO_SAMSUNG, 0xE0E019E6, false, false},
  {"Samsung Smart / Frame", PROTO_SAMSUNG, 0xE0E09966, false, false},
  {"LG Discrete Off",       PROTO_NEC,     0x20DFA35C, false, false},
  {"LG Monitor / Signage",  PROTO_NEC,     0x20DF23DC, false, false},
  {"Hisense Alt",           PROTO_NEC,     0xFDB04F,   false, false},
  {"TCL / Roku TV",         PROTO_NEC,     0x57E3E817, false, false},
  {"Toshiba Main",          PROTO_NEC,     0x02FD48B7, false, false},
  {"Toshiba Regza Alt",     PROTO_NEC,     0x40BF12ED, false, false},
  {"Hitachi Main",          PROTO_NEC,     0x50AF3EC1, false, false},
  {"Hitachi Alt",           PROTO_NEC,     0x00DF0CF3, false, false},
  {"JVC Alt",               PROTO_NEC,     0xC53A19E6, false, false},
  {"Pioneer Plasma/TV",     PROTO_NEC,     0xA55A38C7, false, false},
  {"Insignia / Dynex",      PROTO_NEC,     0x61A0F00F, false, false},
  {"Magnavox / Funai",      PROTO_NEC,     0x00FD00FF, false, false},
  {"China Universal 3",     PROTO_NEC,     0x00FFA25D, false, false},
  {"China Universal 4",     PROTO_NEC,     0x00FF02FD, false, false},
  {"China Universal 5",     PROTO_NEC,     0x00FE50AF, false, false},
  {"China Universal 6",     PROTO_NEC,     0x00FF807F, false, false},
  {"China Universal 7",     PROTO_NEC,     0x00FF12ED, false, false},
  {"China Universal 10",    PROTO_NEC,     0x00FF50AF, false, false},
  {"Skyworth / Coocaa",     PROTO_NEC,     0x0E0E00FF, false, false},
  {"BBK Alt",               PROTO_NEC,     0x00FF629D, false, false}
};

const int numDevices = sizeof(devices) / sizeof(devices[0]);

void pulseIR(long microsecs) {
  while (microsecs > 0) {
    digitalWrite(irPin, HIGH);
    delayMicroseconds(13);
    digitalWrite(irPin, LOW);
    delayMicroseconds(13);
    microsecs -= 26;
  }
}

void sendNEC(uint32_t data, bool isSamsung) {
  if (isSamsung) {
    pulseIR(4500); delayMicroseconds(4500);
  } else {
    pulseIR(9000); delayMicroseconds(4500);
  }
  for (int i = 31; i >= 0; i--) {
    pulseIR(560);
    if (data & (1UL << i)) delayMicroseconds(1690);
    else delayMicroseconds(560);
  }
  pulseIR(560);
}

void sendSony(uint32_t data, int nbits) {
  for (int r = 0; r < 3; r++) {
    pulseIR(2400);
    delayMicroseconds(600);
    for (int i = 0; i < nbits; i++) {
      if (data & (1UL << i)) pulseIR(1200);
      else pulseIR(600);
      delayMicroseconds(600);
    }
    delay(25);
  }
}

void sendRC5(uint32_t data) {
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
void sendSingleDevice(int idx) {
  digitalWrite(ledPin, LOW);
  const IRDevice& dev = devices[idx];
  switch (dev.proto) {
    case PROTO_NEC:     sendNEC(dev.code, false); break;
    case PROTO_SAMSUNG: sendNEC(dev.code, true);  break;
    case PROTO_SONY12:  sendSony(dev.code, 12);   break;
    case PROTO_SONY15:  sendSony(dev.code, 15);   break;
    case PROTO_RC5:     sendRC5(dev.code);        break;
  }
  if (dev.isProjector) {
    delay(400);
    switch (dev.proto) {
      case PROTO_NEC:     sendNEC(dev.code, false); break;
      case PROTO_SAMSUNG: sendNEC(dev.code, true);  break;
      case PROTO_SONY12:  sendSony(dev.code, 12);   break;
      case PROTO_SONY15:  sendSony(dev.code, 15);   break;
      case PROTO_RC5:     sendRC5(dev.code);        break;
    }
  }
  digitalWrite(ledPin, HIGH);
}

void startAttack(bool full) {
  isRunning = true;
  runFullMode = full;
  currentIndex = 0;
  lastActionTime = 0;
  lastActivityTime = millis();
  digitalWrite(ledPin, LOW);
}

void stopAttack() {
  isRunning = false;
  digitalWrite(ledPin, HIGH);
  lastActivityTime = millis();
}

void goToDeepSleep() {
  digitalWrite(ledPin, HIGH);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << btnPin, ESP_GPIO_WAKEUP_GPIO_LOW);
  esp_deep_sleep_start();
}

void handleRoot() {
  lastActivityTime = millis();
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>TV-B-Gone Pro</title><style>";
  html += "body{font-family:sans-serif;background:#121212;color:#fff;text-align:center;margin:0;padding:15px;}";
  html += "h2{color:#00e676;margin-bottom:5px;}";
  html += ".btn{display:block;width:100%;padding:16px;margin:10px 0;font-size:18px;font-weight:bold;border:none;border-radius:10px;color:#fff;}";
  html += ".fast{background:#ff9100;} .full{background:#ff1744;} .stop{background:#424242;} .sleep{background:#2979ff;font-size:14px;}";
  html += ".grid{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:15px;}";
  html += ".item{background:#1e1e1e;border:1px solid #333;color:#eee;padding:12px 5px;border-radius:8px;font-size:13px;}";
  html += "</style></head><body>";
  html += "<h2>TV-B-Gone ESP32</h2>";
  html += "<button class='btn fast' onclick=\"fetch('/fast')\">БЫСТРЫЙ УДАР (ТОП-12)</button>";
  html += "<button class='btn full' onclick=\"fetch('/full')\">ПОЛНАЯ БАЗА (ВСЕ ТВ)</button>";
  html += "<button class='btn stop' onclick=\"fetch('/stop')\">СТОП</button>";
  html += "<button class='btn sleep' onclick=\"fetch('/sleep')\">УСЫПИТЬ ПЛАТУ</button>";
  html += "<h3>Точечный выбор:</h3><div class='grid'>";
  for (int i = 0; i < numDevices; i++) {
    html += "<button class='item' onclick=\"fetch('/one?id=" + String(i) + "')\">" + String(devices[i].name) + "</button>";
  }
  html += "</div></body></html>";
  server.send(200, "text/html", html);
}

void handleFast() { startAttack(false); server.send(200, "text/plain", "OK"); }
void handleFull() { startAttack(true);  server.send(200, "text/plain", "OK"); }
void handleStop() { stopAttack();       server.send(200, "text/plain", "OK"); }
void handleSleep(){ server.send(200, "text/plain", "SLEEP"); delay(200); goToDeepSleep(); }
void handleOne()  {
  lastActivityTime = millis();
  if (server.hasArg("id")) {
    int id = server.arg("id").toInt();
    if (id >= 0 && id < numDevices) sendSingleDevice(id);
  }
  server.send(200, "text/plain", "OK");
}

void setup() {
  pinMode(irPin, OUTPUT);
  pinMode(btnPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, HIGH);

  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO) {
    startAttack(false);
  }

  WiFi.mode(WIFI_AP);
  WiFi.softAP(apSSID);
  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/fast", handleFast);
  server.on("/full", handleFull);
  server.on("/stop", handleStop);
  server.on("/sleep", handleSleep);
  server.on("/one", handleOne);
  server.onNotFound(handleRoot);
  server.begin();

  lastActivityTime = millis();
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();

  static bool btnPressed = false;
  static unsigned long pressStart = 0;

  if (digitalRead(btnPin) == LOW) {
    if (!btnPressed) {
      btnPressed = true;
      pressStart = millis();
    }
  } else if (btnPressed) {
    unsigned long duration = millis() - pressStart;
    btnPressed = false;

    if (duration > 50) {
      if (isRunning) {
        stopAttack();
      } else if (duration >= 800) {
        startAttack(true);
      } else {
        startAttack(false);
      }
    }
  }

  if (isRunning && (millis() - lastActionTime >= 110)) {
    while (currentIndex < numDevices) {
      if (runFullMode || devices[currentIndex].isTop) {
        sendSingleDevice(currentIndex);
        currentIndex++;
        lastActionTime = millis();
        break;
      }
      currentIndex++;
    }

    if (currentIndex >= numDevices) {
      stopAttack();
    }
  }

  if (!isRunning && (millis() - lastActivityTime > SLEEP_TIMEOUT)) {
    goToDeepSleep();
  }
}
