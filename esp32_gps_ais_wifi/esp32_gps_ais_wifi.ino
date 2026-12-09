#include <WiFi.h>
#include "esp_system.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// ================= CAU HINH =================
const char* AP_SSID = "ESP32-NMEA";
const char* AP_PASS = "12345678";
const int   AP_CHANNEL = 6;

const char* STA_SSID = "";
const char* STA_PASS = "";

const uint16_t TCP_PORT = 10110;

const uint32_t GPS_BAUD = 9600;
const int GPS_RX = 25;
const int GPS_TX = 26;

const uint32_t AIS_BAUD = 38400;
const int AIS_RX = 16;
const int AIS_TX = 17;

const int MAX_CLIENTS = 4;
const int LED_PIN = 2;

const bool DISABLE_BROWNOUT = true;
const bool LOW_TX_POWER = true;
// ============================================

HardwareSerial GPSSerial(1);
HardwareSerial AISSerial(2);

WiFiServer server(TCP_PORT);
WiFiClient clients[MAX_CLIENTS];
bool apOk = false;

struct NmeaPort {
  const char* name;
  HardwareSerial* serial;
  char buf[128];
  size_t len;
  uint32_t ok;
  uint32_t bad;
};

NmeaPort gps = {"GPS", &GPSSerial, {0}, 0, 0, 0};
NmeaPort ais = {"AIS", &AISSerial, {0}, 0, 0, 0};

static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

static bool checksumOk(const char* s, size_t n) {
  uint8_t x = 0;
  size_t i = 1;
  while (i < n && s[i] != '*') x ^= (uint8_t)s[i++];
  if (i + 2 >= n) return false;
  int h1 = hexVal(s[i + 1]), h2 = hexVal(s[i + 2]);
  if (h1 < 0 || h2 < 0) return false;
  return x == (uint8_t)((h1 << 4) | h2);
}

static int countClients() {
  int n = 0;
  for (int i = 0; i < MAX_CLIENTS; i++)
    if (clients[i] && clients[i].connected()) n++;
  return n;
}

static void broadcast(const char* line, size_t n) {
  Serial.write((const uint8_t*)line, n);
  Serial.print("\r\n");

  uint8_t out[132];
  memcpy(out, line, n);
  out[n] = '\r';
  out[n + 1] = '\n';
  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (clients[i] && clients[i].connected()) clients[i].write(out, n + 2);
  }
}

static void pollPort(NmeaPort& p) {
  int budget = 512;
  while (p.serial->available() && budget-- > 0) {
    char c = (char)p.serial->read();
    if (c == '$' || c == '!') {
      p.len = 0;
      p.buf[p.len++] = c;
    } else if (c == '\r' || c == '\n') {
      if (p.len > 0) {
        p.buf[p.len] = 0;
        if (checksumOk(p.buf, p.len)) {
          p.ok++;
          broadcast(p.buf, p.len);
        } else {
          p.bad++;
        }
        p.len = 0;
      }
    } else if (p.len > 0) {
      if (p.len < sizeof(p.buf) - 1) p.buf[p.len++] = c;
      else p.len = 0;
    }
  }
}

static void acceptClients() {
  if (!apOk) return;
  WiFiClient nc = server.available();
  if (!nc) return;
  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (!clients[i] || !clients[i].connected()) {
      clients[i].stop();
      clients[i] = nc;
      clients[i].setNoDelay(true);
      Serial.printf("# Client %d ket noi: %s\r\n", i, nc.remoteIP().toString().c_str());
      return;
    }
  }
  nc.stop();
}

static const char* resetText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:  return "bat nguon";
    case ESP_RST_EXT:      return "nut EN";
    case ESP_RST_SW:       return "phan mem";
    case ESP_RST_PANIC:    return "LOI CHUONG TRINH (panic)";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "watchdog";
    case ESP_RST_BROWNOUT: return "SUT NGUON (brownout)";
    default:               return "khac";
  }
}

static bool startWiFi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_OFF);
  delay(300);
  WiFi.mode(strlen(STA_SSID) > 0 ? WIFI_AP_STA : WIFI_AP);
  delay(300);

  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  bool ok = WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL, 0, MAX_CLIENTS);

  if (ok) {
    if (LOW_TX_POWER) WiFi.setTxPower(WIFI_POWER_15dBm);
    if (strlen(STA_SSID) > 0) WiFi.begin(STA_SSID, STA_PASS);
    Serial.printf("# WiFi DA PHAT: %s / mat khau: %s / kenh %d\r\n", AP_SSID, AP_PASS, AP_CHANNEL);
    Serial.printf("# Ket noi TCP toi %s cong %u\r\n", WiFi.softAPIP().toString().c_str(), TCP_PORT);
  } else {
    Serial.println("# LOI: khong phat duoc WiFi, se thu lai...");
  }
  return ok;
}

static void updateLed() {
  static uint32_t t = 0;
  static bool s = false;
  if (apOk && countClients() > 0) {
    digitalWrite(LED_PIN, HIGH);
    return;
  }
  uint32_t half = apOk ? 500 : 80;
  if (millis() - t >= half) {
    t = millis();
    s = !s;
    digitalWrite(LED_PIN, s);
  }
}

void setup() {
  if (DISABLE_BROWNOUT) WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  pinMode(LED_PIN, OUTPUT);
  Serial.begin(115200);

  for (int i = 0; i < 6; i++) {
    digitalWrite(LED_PIN, i & 1 ? LOW : HIGH);
    delay(150);
  }
  digitalWrite(LED_PIN, LOW);
  delay(1000);

  Serial.println();
  Serial.println("# ESP32 GPS + AIS -> WiFi (v2)");
  esp_reset_reason_t r = esp_reset_reason();
  Serial.printf("# Ly do khoi dong: %s\r\n", resetText(r));

  apOk = startWiFi();
  server.begin();
  server.setNoDelay(true);

  GPSSerial.setRxBufferSize(1024);
  AISSerial.setRxBufferSize(1024);
  GPSSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  AISSerial.begin(AIS_BAUD, SERIAL_8N1, AIS_RX, AIS_TX);
}

void loop() {
  acceptClients();
  pollPort(gps);
  pollPort(ais);
  updateLed();

  static uint32_t lastRetry = 0;
  if (!apOk && millis() - lastRetry >= 5000) {
    lastRetry = millis();
    apOk = startWiFi();
  }

  static uint32_t lastStatus = 0;
  if (millis() - lastStatus >= 10000) {
    lastStatus = millis();
    Serial.printf("# WiFi:%s | May noi WiFi:%d | Client TCP:%d | GPS ok:%lu loi:%lu | AIS ok:%lu loi:%lu",
                  apOk ? "BAT" : "LOI", WiFi.softAPgetStationNum(), countClients(),
                  (unsigned long)gps.ok, (unsigned long)gps.bad,
                  (unsigned long)ais.ok, (unsigned long)ais.bad);
    if (WiFi.status() == WL_CONNECTED)
      Serial.printf(" | STA IP: %s", WiFi.localIP().toString().c_str());
    Serial.print("\r\n");
  }
}
