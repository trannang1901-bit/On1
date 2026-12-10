/*
  ESP32 - Cau noi GPS/AIS qua WiFi + MAY LAI TU DONG (v2)

  Huong mui tau = gyro ICM-20602 (tich phan) hieu chinh bang COG cua GPS.
  Banh lai khong co cam bien: vi tri duoc UOC LUONG bang thoi gian motor chay.
  Mach motor: SHB12 (Cc-Smart) che do 2 PWM/DIR: IN1 = PWM (D18), IN2 = chieu (D19), GND chung.

  Lenh (giong nhau o ca 3 duong):
    - Web:  http://192.168.4.1/cmd?c=LEFT,400     (ung dung Hai Trinh gui theo duong nay)
    - TCP cong 10110: dong "LEFT,400" hoac "$PAPC,LEFT,400*hh"
    - Cong USB (Serial 115200): go "LEFT,400" roi Enter
  ON / OFF        mo / tat dong co (giong ARM / DISARM). Bat nguon luon o trang thai TAT.
  STOP            dung motor ngay, thoat AUTO (ve STBY), dong co van MO
  LEFT,ms RIGHT,ms  quay trai / phai trong ms mili giay (mac dinh 400, toi da 1000).
                  Giu nut tren ung dung = gui lai moi 200 ms; mat lenh thi motor tu dung khi het ms.
  AUTO, STBY, S1, S10 (sang phai), P1, P10 (sang trai), PORT, STBD (quay thu 0,5 s), CENTER, CAL, ACK
  $PHTMO,L|R|S,ms,...  lenh mo-to kieu may A33 (L trai, R phai, S dung) qua TCP
  Tau gui lai: $HCHDT (huong), $PAPS (trang thai), $PAPR (tra loi lenh); web /status (JSON).

  AN TOAN: mac dinh TAT dong co khi bat nguon, phai gui ON (nut "MO DONG CO").
*/

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <math.h>
#include <string.h>
#include <strings.h>
#include "esp_system.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// ================= CAU HINH WIFI / NMEA =================
const char* AP_SSID = "ESP32-NMEA";
const char* AP_PASS = "12345678";
const int   AP_CHANNEL = 6;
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

// ================= CAU HINH IMU ICM-20602 (I2C) =================
const int IMU_SDA = 21;
const int IMU_SCL = 22;
// Truc Z huong LEN TREN: -1. Neu huong hien tren web quay nguoc chieu thi doi thanh 1
const float GYRO_SIGN = -1.0f;
const float GYRO_LSB_PER_DPS = 65.5f;   // thang +-500 dps

// ================= CAU HINH MOTOR LAI (SHB12A) - KIEM TRA LAI KHI DAU DAY =================
enum MotorMode { MOTOR_IN1_IN2, MOTOR_PWM_DIR };
const MotorMode MOTOR_MODE = MOTOR_PWM_DIR;  // SHB12 (DIP che do 2): PWM_DIR, A=PWM, B=chieu | mach 2 chan PWM (BTS7960...): IN1_IN2
const int MOTOR_PIN_A = 18;
const int MOTOR_PIN_B = 19;
const bool MOTOR_INVERT = false;             // dao chieu quay neu sai
const uint8_t MOTOR_DUTY = 180;              // 0..255
const uint32_t MOTOR_PWM_HZ = 5000;

const int  STBY_BUTTON_PIN = 27;             // nut vat ly (noi GND) = ve STANDBY ngay
const bool USE_LIMIT_SWITCHES = false;
const int  LIMIT_PORT_PIN = 32;              // cong tac hanh trinh trai (noi GND khi cham)
const int  LIMIT_STBD_PIN = 33;              // cong tac hanh trinh phai

// ================= THONG SO BANH LAI / DIEU KHIEN =================
const float RUDDER_LIMIT_DEG = 25.0f;        // gioi han mem
const float RUDDER_CMD_MAX   = 20.0f;
const float RUDDER_DEG_PER_SEC = 6.0f;       // TOC DO BANH LAI o MOTOR_DUTY - PHAI DO LAI
const float START_DEG = 1.5f;                // sai lech bat dau cho motor chay
const float STOP_DEG  = 0.5f;
const float KP = 1.0f;
const float KI = 0.02f;
const float KD = 2.0f;
const float I_MAX = 6.0f;
const uint32_t MAX_RUN_MS = 6000;            // motor chay lien tuc toi da
const uint32_t JOG_MS = 500;
const uint32_t MAN_MS_DEF = 400;             // LEFT/RIGHT khong ghi so ms
const uint32_t MAN_MS_MAX = 1000;            // toi da cho mot lenh quay tay
const uint32_t REVERSE_PAUSE_MS = 150;       // dao chieu: dung motor mot chut truoc
const float MIN_SPEED_KN = 1.5f;             // toc do toi thieu de tin COG
const float GPS_ALPHA = 0.10f;               // muc hieu chinh gyro theo COG moi giay
const uint32_t HEADING_TIMEOUT_MS = 30000;   // qua thoi gian nay khong co COG tot -> STANDBY
// ============================================================

HardwareSerial GPSSerial(1);
HardwareSerial AISSerial(2);
WiFiServer nmeaServer(TCP_PORT);
WebServer web(80);
WiFiClient clients[MAX_CLIENTS];
char rxBuf[MAX_CLIENTS][96];
uint8_t rxLen[MAX_CLIENTS];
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

// ---- Trang thai may lai ----
enum ApMode { AP_STBY, AP_AUTO };
ApMode apMode = AP_STBY;
bool armed = false;
float yaw = 0, yawRate = 0, yawRateF = 0, gyroBias = 0;
bool headingValid = false, imuOk = false, gpsFixOk = false;
float sogKn = 0, cogDeg = 0;
uint32_t lastGpsCorrMs = 0;
float targetHdg = 0, rudderEst = 0, rudderCmd = 0, iTerm = 0;
int wantDir = 0, motorDir = 0, jogDir = 0;
uint32_t jogUntil = 0, motorOnSince = 0, lockUntil = 0;
uint8_t imuAddr = 0x68;
uint8_t imuFail = 0;
char alarmMsg[48] = "";

// ============ TIEN ICH ============
static float wrap360(float a) { while (a < 0) a += 360.0f; while (a >= 360.0f) a -= 360.0f; return a; }
static float wrap180(float a) { while (a > 180.0f) a -= 360.0f; while (a < -180.0f) a += 360.0f; return a; }
static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}
static bool checksumOk(const char* s, size_t n) {
  uint8_t x = 0; size_t i = 1;
  while (i < n && s[i] != '*') x ^= (uint8_t)s[i++];
  if (i + 2 >= n) return false;
  int h1 = hexVal(s[i + 1]), h2 = hexVal(s[i + 2]);
  if (h1 < 0 || h2 < 0) return false;
  return x == (uint8_t)((h1 << 4) | h2);
}
static void setAlarm(const char* m) { strncpy(alarmMsg, m, sizeof(alarmMsg) - 1); alarmMsg[sizeof(alarmMsg) - 1] = 0; }
static int countClients() {
  int n = 0;
  for (int i = 0; i < MAX_CLIENTS; i++) if (clients[i] && clients[i].connected()) n++;
  return n;
}
static void sendToClients(const uint8_t* d, size_t n) {
  for (int i = 0; i < MAX_CLIENTS; i++)
    if (clients[i] && clients[i].connected()) clients[i].write(d, n);
}
// Gui cau NMEA tu than ("PAPS,...") them $, checksum, CRLF
static void sendSentence(const char* body) {
  uint8_t x = 0;
  for (const char* p = body; *p; p++) x ^= (uint8_t)*p;
  char out[120];
  int n = snprintf(out, sizeof(out), "$%s*%02X\r\n", body, x);
  if (n > 0) sendToClients((const uint8_t*)out, (size_t)n);
}

// ============ MOTOR ============
static void motorOutput(int dir) {
  uint8_t duty = (dir == 0) ? 0 : MOTOR_DUTY;
  int d = MOTOR_INVERT ? -dir : dir;
  if (MOTOR_MODE == MOTOR_IN1_IN2) {
    ledcWrite(MOTOR_PIN_A, d > 0 ? duty : 0);
    ledcWrite(MOTOR_PIN_B, d < 0 ? duty : 0);
  } else {
    digitalWrite(MOTOR_PIN_B, d > 0 ? HIGH : LOW);
    ledcWrite(MOTOR_PIN_A, duty);
  }
}
static void motorStopNow() { motorDir = 0; wantDir = 0; jogDir = 0; motorOutput(0); }

static bool limitPort() { return USE_LIMIT_SWITCHES && digitalRead(LIMIT_PORT_PIN) == LOW; }
static bool limitStbd() { return USE_LIMIT_SWITCHES && digitalRead(LIMIT_STBD_PIN) == LOW; }

static void motorTask(uint32_t now) {
  static uint32_t last = 0;
  if (last == 0) last = now;
  float dt = (now - last) / 1000.0f;
  last = now;
  if (dt > 0.2f) dt = 0.2f;

  if (motorDir != 0) {                         // uoc luong vi tri banh lai
    rudderEst += motorDir * RUDDER_DEG_PER_SEC * dt;
    if (rudderEst > RUDDER_LIMIT_DEG + 5) rudderEst = RUDDER_LIMIT_DEG + 5;
    if (rudderEst < -RUDDER_LIMIT_DEG - 5) rudderEst = -RUDDER_LIMIT_DEG - 5;
  }
  if (limitPort()) rudderEst = -RUDDER_LIMIT_DEG;
  if (limitStbd()) rudderEst = RUDDER_LIMIT_DEG;

  int d = 0;
  if (jogDir != 0) {
    if (now < jogUntil) d = jogDir; else jogDir = 0;
  } else if (apMode == AP_AUTO) {
    d = wantDir;
  }
  if (!armed || now < lockUntil) d = 0;
  if (d > 0 && (rudderEst >= RUDDER_LIMIT_DEG || limitStbd())) d = 0;
  if (d < 0 && (rudderEst <= -RUDDER_LIMIT_DEG || limitPort())) d = 0;
  if (d != 0 && motorDir == d && (now - motorOnSince) > MAX_RUN_MS) {
    d = 0; lockUntil = now + 3000; setAlarm("Motor chay qua lau");
  }
  static uint32_t pauseUntil = 0;              // dao chieu ngay: dung REVERSE_PAUSE_MS cho mach cau H
  if (d != 0 && motorDir != 0 && d != motorDir) pauseUntil = now + REVERSE_PAUSE_MS;
  if ((int32_t)(pauseUntil - now) > 0) d = 0;
  if (d != motorDir) {
    motorDir = d;
    motorOutput(d);
    if (d != 0) motorOnSince = now;
  }
}

// ============ IMU ICM-20602 ============
static bool writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(imuAddr); Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}
static bool readRegs(uint8_t reg, uint8_t* buf, size_t n) {
  Wire.beginTransmission(imuAddr); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)imuAddr, (int)n, (int)true) != (int)n) return false;
  for (size_t i = 0; i < n; i++) buf[i] = (uint8_t)Wire.read();
  return true;
}
static bool imuInit() {
  const uint8_t addrs[2] = {0x68, 0x69};
  bool found = false;
  for (int i = 0; i < 2 && !found; i++) {
    imuAddr = addrs[i];
    uint8_t who = 0;
    if (readRegs(0x75, &who, 1)) {
      Serial.printf("# IMU 0x%02X WHO_AM_I=0x%02X\r\n", imuAddr, who);
      if (who == 0x12) found = true;
    }
  }
  if (!found) return false;
  writeReg(0x6B, 0x80); delay(100);   // reset
  writeReg(0x6B, 0x01); delay(50);    // clock tu dong
  writeReg(0x6C, 0x00);
  writeReg(0x1A, 0x03);               // loc so gyro ~41Hz
  writeReg(0x19, 9);                  // 100Hz
  writeReg(0x1B, 0x08);               // +-500 dps
  writeReg(0x1C, 0x00);
  delay(50);
  return true;
}
static bool calibrateGyro() {
  if (!imuOk) return false;
  float sum = 0, mn = 1e9f, mx = -1e9f; int n = 0;
  for (int i = 0; i < 150; i++) {
    uint8_t b[2];
    if (readRegs(0x47, b, 2)) {
      float v = ((int16_t)((b[0] << 8) | b[1])) / GYRO_LSB_PER_DPS;
      sum += v; mn = fminf(mn, v); mx = fmaxf(mx, v); n++;
    }
    delay(10);
  }
  if (n < 100 || (mx - mn) > 3.0f) return false;   // tau dang lac -> khong tin
  gyroBias = sum / n;
  return true;
}
static void imuTask(uint32_t now) {
  static uint32_t last = 0;
  if (last == 0) { last = now; return; }
  if (now - last < 20) return;
  float dt = (now - last) / 1000.0f;
  last = now;
  if (dt > 0.1f) dt = 0.1f;
  if (!imuOk) return;
  uint8_t b[2];
  if (!readRegs(0x47, b, 2)) {
    if (++imuFail > 25) { imuOk = false; setAlarm("Mat IMU"); if (apMode == AP_AUTO) { apMode = AP_STBY; wantDir = 0; } }
    return;
  }
  imuFail = 0;
  float dps = ((int16_t)((b[0] << 8) | b[1])) / GYRO_LSB_PER_DPS - gyroBias;
  float rate = GYRO_SIGN * dps;
  if (fabsf(rate) < 0.08f) rate = 0;
  yawRate = rate;
  yawRateF += 0.2f * (rate - yawRateF);
  if (headingValid) yaw = wrap360(yaw + rate * dt);
}

// ============ GPS (RMC) ============
static void onGpsLine(const char* line) {
  if (strlen(line) < 7 || strncmp(line + 3, "RMC", 3) != 0) return;
  char tmp[128];
  strncpy(tmp, line, sizeof(tmp) - 1); tmp[sizeof(tmp) - 1] = 0;
  char* f[12]; int n = 0; char* p = tmp;
  while (n < 12) {
    f[n++] = p;
    char* c = strchr(p, ',');
    if (!c) break;
    *c = 0; p = c + 1;
  }
  if (n < 9) return;
  gpsFixOk = (f[2][0] == 'A');
  if (!gpsFixOk) return;
  sogKn = (float)atof(f[7]);
  if (f[8][0] == 0) return;
  cogDeg = (float)atof(f[8]);
  if (sogKn >= MIN_SPEED_KN) {
    if (!headingValid) { yaw = cogDeg; headingValid = true; }
    else yaw = wrap360(yaw + GPS_ALPHA * wrap180(cogDeg - yaw));
    lastGpsCorrMs = millis();
  }
}
static bool headingTrusted() {
  return imuOk && headingValid && (millis() - lastGpsCorrMs < HEADING_TIMEOUT_MS);
}

// ============ BO DIEU KHIEN ============
static void disengage(const char* why) {
  apMode = AP_STBY; wantDir = 0; setAlarm(why);
}
static void controlTask(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 100) return;
  float dt = (now - last) / 1000.0f;
  last = now;
  if (dt > 0.3f) dt = 0.3f;
  if (apMode != AP_AUTO) { wantDir = 0; return; }
  if (!headingTrusted()) { disengage("Mat huong GPS/gyro - STANDBY"); return; }

  float e = wrap180(targetHdg - yaw);
  if (fabsf(e) < 20.0f) {
    iTerm += KI * e * dt;
    if (iTerm > I_MAX) iTerm = I_MAX;
    if (iTerm < -I_MAX) iTerm = -I_MAX;
  }
  float cmd = KP * e + iTerm - KD * yawRateF;
  if (cmd > RUDDER_CMD_MAX) cmd = RUDDER_CMD_MAX;
  if (cmd < -RUDDER_CMD_MAX) cmd = -RUDDER_CMD_MAX;
  rudderCmd = cmd;

  float diff = cmd - rudderEst;
  if (wantDir == 0) {
    if (fabsf(diff) > START_DEG) wantDir = diff > 0 ? 1 : -1;
  } else {
    if (fabsf(diff) < STOP_DEG || diff * wantDir < 0) wantDir = 0;
  }

  static uint32_t offSince = 0;               // canh bao lech huong lon
  if (fabsf(e) > 45.0f) {
    if (offSince == 0) offSince = now;
    if (now - offSince > 10000) setAlarm("Lech huong lon > 45 do");
  } else offSince = 0;
}

// ============ LENH ============
static const char* handleCommand(const char* in) {
  char c[24];
  while (*in == ' ') in++;
  strncpy(c, in, sizeof(c) - 1); c[sizeof(c) - 1] = 0;
  for (char* p = c; *p; p++) { if (*p == '\r' || *p == '\n') *p = 0; else if (*p >= 'a' && *p <= 'z') *p -= 32; }
  if (c[0] == '+') { c[0] = 'S'; }            // +1 -> S1
  else if (c[0] == '-') { c[0] = 'P'; }       // -10 -> P10
  char* arg = NULL;                           // tham so: "LEFT,400" hoac "LEFT 400"
  for (char* p = c; *p; p++) if (*p == ',' || *p == ' ') { *p = 0; arg = p + 1; break; }

  if (!strcmp(c, "ARM") || !strcmp(c, "ON"))     { armed = true; alarmMsg[0] = 0; lockUntil = 0; return "OK da MO dong co"; }
  if (!strcmp(c, "DISARM") || !strcmp(c, "OFF")) { armed = false; apMode = AP_STBY; motorStopNow(); return "OK da TAT dong co"; }
  if (!strcmp(c, "STOP"))   { apMode = AP_STBY; motorStopNow(); return "OK DUNG motor"; }
  if (!strcmp(c, "LEFT") || !strcmp(c, "RIGHT")) {
    if (!armed) return "LOI dong co dang TAT (gui ON)";
    uint32_t ms = arg && *arg ? (uint32_t)atoi(arg) : MAN_MS_DEF;
    if (ms < 50) ms = 50;
    if (ms > MAN_MS_MAX) ms = MAN_MS_MAX;
    apMode = AP_STBY; wantDir = 0;
    jogDir = (c[0] == 'R') ? 1 : -1; jogUntil = millis() + ms;
    if (millis() < lockUntil) return "LOI motor dang nghi (chay qua lau)";
    if (jogDir > 0 && (rudderEst >= RUDDER_LIMIT_DEG || limitStbd())) return "LOI het lai PHAI";
    if (jogDir < 0 && (rudderEst <= -RUDDER_LIMIT_DEG || limitPort())) return "LOI het lai TRAI";
    return jogDir > 0 ? "OK quay PHAI" : "OK quay TRAI";
  }
  if (!strcmp(c, "STBY"))   { apMode = AP_STBY; wantDir = 0; return "OK STANDBY"; }
  if (!strcmp(c, "ACK"))    { alarmMsg[0] = 0; return "OK"; }
  if (!strcmp(c, "CENTER")) { rudderEst = 0; iTerm = 0; return "OK banh lai = giua"; }
  if (!strcmp(c, "CAL")) {
    if (apMode == AP_AUTO) return "LOI dang AUTO";
    return calibrateGyro() ? "OK da hieu chuan gyro" : "LOI tau dang lac/IMU loi";
  }
  if (!strcmp(c, "AUTO")) {
    if (!armed) return "LOI chua cho phep motor (ARM)";
    if (!imuOk) return "LOI khong co IMU";
    if (!headingTrusted()) return "LOI chua co huong (can GPS toc do > 1.5 kn)";
    alarmMsg[0] = 0; targetHdg = yaw; iTerm = 0; wantDir = 0; apMode = AP_AUTO;
    return "OK AUTO";
  }
  if (!strcmp(c, "PORT") || !strcmp(c, "STBD")) {
    if (!armed) return "LOI chua cho phep motor (ARM)";
    apMode = AP_STBY; wantDir = 0;
    jogDir = (c[0] == 'S') ? 1 : -1; jogUntil = millis() + JOG_MS;
    return "OK quay thu";
  }
  if ((c[0] == 'S' || c[0] == 'P') && (!strcmp(c + 1, "1") || !strcmp(c + 1, "10"))) {
    if (apMode != AP_AUTO) return "LOI chua o AUTO";
    float step = (float)atoi(c + 1) * (c[0] == 'S' ? 1.0f : -1.0f);
    targetHdg = wrap360(targetHdg + step);
    return "OK";
  }
  return "LOI lenh khong hop le";
}

// cau co "*hh" thi phai dung checksum; khong co "*" thi nhan luon (go tay)
static bool starOk(char* line) {
  char* star = strchr(line, '*');
  if (!star) return true;
  bool ok = checksumOk(line, strlen(line));
  *star = 0;
  return ok;
}
// $PHTMO,L|R|S,ms,... (lenh mo-to kieu may A33): L trai, R phai, S dung; khong tra loi (5 lan/giay)
static void onPhtmo(char* line) {
  if (!starOk(line)) return;
  char dch = line[7];
  int ms = atoi(line + 9);
  if (dch == 'S') { if (jogDir != 0) jogDir = 0; return; }
  if ((dch != 'L' && dch != 'R') || !armed) return;
  if (ms < 0) ms = 0;
  if (ms > (int)MAN_MS_MAX) ms = MAN_MS_MAX;
  apMode = AP_STBY; wantDir = 0;
  jogDir = dch == 'R' ? 1 : -1; jogUntil = millis() + (uint32_t)ms;
}
static void handleClientLine(int idx, char* line) {
  char* cmd = line;
  if (strncmp(line, "$PHTMO,", 7) == 0) { onPhtmo(line); return; }
  if (strncmp(line, "$PAPC,", 6) == 0) {
    if (!starOk(line)) return;
    cmd = line + 6;
  } else if (line[0] == '$' || line[0] == '!') {
    return;                                   // cau NMEA khac -> bo qua
  }
  const char* res = handleCommand(cmd);
  char body[80];
  snprintf(body, sizeof(body), "PAPR,%s", res);
  for (char* p = body; *p; p++) if (*p == '$' || *p == '*') *p = '_';
  uint8_t x = 0;
  for (char* p = body; *p; p++) x ^= (uint8_t)*p;
  char out[100];
  int n = snprintf(out, sizeof(out), "$%s*%02X\r\n", body, x);
  if (n > 0 && clients[idx] && clients[idx].connected()) clients[idx].write((const uint8_t*)out, (size_t)n);
}
// lenh go tu cong USB (Serial Monitor, ung dung nap ESP32): "LEFT,400" + Enter
static void readSerialCommands() {
  static char buf[64]; static uint8_t n = 0;
  int guard = 64;
  while (Serial.available() && guard-- > 0) {
    int ch = Serial.read();
    if (ch < 0) break;
    if (ch == '\r' || ch == '\n') {
      if (n > 0) {
        buf[n] = 0; n = 0;
        char* cmd = buf;
        if (strncmp(buf, "$PAPC,", 6) == 0) { if (!starOk(buf)) continue; cmd = buf + 6; }
        Serial.printf("# %s -> %s\r\n", cmd, handleCommand(cmd));
      }
    } else if (n < sizeof(buf) - 1) buf[n++] = (char)ch;
    else n = 0;
  }
}
static void readClientCommands() {
  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (!clients[i] || !clients[i].connected()) continue;
    int guard = 64;
    while (clients[i].available() && guard-- > 0) {
      int ch = clients[i].read();
      if (ch < 0) break;
      if (ch == '\r' || ch == '\n') {
        if (rxLen[i] > 0) { rxBuf[i][rxLen[i]] = 0; handleClientLine(i, rxBuf[i]); rxLen[i] = 0; }
      } else if (rxLen[i] < sizeof(rxBuf[i]) - 1) {
        rxBuf[i][rxLen[i]++] = (char)ch;
      } else rxLen[i] = 0;
    }
  }
}

// ============ NMEA GPS/AIS ============
static void broadcast(const char* line, size_t n) {
  Serial.write((const uint8_t*)line, n);
  Serial.print("\r\n");
  uint8_t out[132];
  memcpy(out, line, n);
  out[n] = '\r'; out[n + 1] = '\n';
  sendToClients(out, n + 2);
}
static void pollPort(NmeaPort& p) {
  int budget = 512;
  while (p.serial->available() && budget-- > 0) {
    char c = (char)p.serial->read();
    if (c == '$' || c == '!') { p.len = 0; p.buf[p.len++] = c; }
    else if (c == '\r' || c == '\n') {
      if (p.len > 0) {
        p.buf[p.len] = 0;
        if (checksumOk(p.buf, p.len)) {
          p.ok++;
          if (&p == &gps) onGpsLine(p.buf);
          broadcast(p.buf, p.len);
        } else p.bad++;
        p.len = 0;
      }
    } else if (p.len > 0) {
      if (p.len < sizeof(p.buf) - 1) p.buf[p.len++] = c; else p.len = 0;
    }
  }
}
static void acceptClients() {
  if (!apOk) return;
  WiFiClient nc = nmeaServer.available();
  if (!nc) return;
  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (!clients[i] || !clients[i].connected()) {
      clients[i].stop();
      clients[i] = nc;
      clients[i].setNoDelay(true);
      rxLen[i] = 0;
      Serial.printf("# Client %d ket noi: %s\r\n", i, nc.remoteIP().toString().c_str());
      return;
    }
  }
  nc.stop();
}

// ============ WEB ============
const char PAGE[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>May lai</title><style>
body{font-family:sans-serif;margin:8px;background:#111;color:#eee}
.v{font-size:44px;font-weight:bold}.s{font-size:14px;color:#9ab;margin:4px 0}
button{font-size:21px;padding:14px 2px;margin:3px;border:0;border-radius:10px;background:#345;color:#fff;width:23%}
.w{width:48%}.g{background:#186a3b}.r{background:#922}.y{background:#7d6608}
#al{color:#f66;font-weight:bold;min-height:22px}
</style></head><body>
<div class=s>HUONG MUI TAU</div><div class=v id=h>---</div>
<div class=s>HUONG DAT: <b id=t>---</b> &nbsp; BANH LAI: <b id=r>---</b> &nbsp; TOC DO: <b id=v>---</b> kn</div>
<div class=s>CHE DO: <b id=m>---</b> &nbsp; DONG CO: <b id=a>---</b> <b id=q></b></div>
<div id=al></div>
<div><button class="w g" onclick="c('AUTO')">AUTO</button><button class="w r" onclick="c('STBY')">STBY</button></div>
<div><button onclick="c('P10')">-10</button><button onclick="c('P1')">-1</button><button onclick="c('S1')">+1</button><button onclick="c('S10')">+10</button></div>
<div><button class="w" onpointerdown="h('LEFT')" onpointerup="r()" onpointerleave="r()" onpointercancel="r()">&#9664; Trai (giu)</button><button class="w" onpointerdown="h('RIGHT')" onpointerup="r()" onpointerleave="r()" onpointercancel="r()">Phai (giu) &#9654;</button></div>
<div><button class="w y" onclick="c('ON')">MO DONG CO</button><button class="w" onclick="c('OFF')">TAT DONG CO</button></div>
<div><button class="r" style="width:97%" onclick="c('STOP')">DUNG MOTOR</button></div>
<div><button class="w" onclick="c('CENTER')">Banh lai = giua</button><button class="w" onclick="c('CAL')">Hieu chuan gyro</button></div>
<div class=s id=msg></div>
<script>
const $=i=>document.getElementById(i);
function c(x){fetch('/cmd?c='+x).then(r=>r.text()).then(t=>{$('msg').textContent=t});}
let hold=0;function h(x){c(x+',400');clearInterval(hold);hold=setInterval(()=>c(x+',400'),200);}
function r(){if(hold){clearInterval(hold);hold=0;c('STOP');}}
function u(){fetch('/status').then(r=>r.json()).then(j=>{
$('h').textContent=j.hdgOk?j.hdg.toFixed(0)+'\u00b0':'chua co huong';
$('t').textContent=j.mode=='AUTO'?j.tgt.toFixed(0)+'\u00b0':'---';
$('r').textContent=j.rud.toFixed(1)+'\u00b0';$('v').textContent=j.sog.toFixed(1);
$('m').textContent=j.mode;$('a').textContent=j.armed?'MO':'TAT';$('al').textContent=j.alarm;
$('q').textContent=j.motor>0?'QUAY PHAI \u25B6':j.motor<0?'\u25C0 QUAY TRAI':'';
}).catch(e=>{});}
setInterval(u,500);u();
</script></body></html>)HTML";

static void webRoot() { web.send(200, "text/html; charset=utf-8", PAGE); }
// ung dung Hai Trinh goi tu trang khac nguon (https://appassets...) nen can CORS
static void cors() {
  web.sendHeader("Access-Control-Allow-Origin", "*");
  web.sendHeader("Access-Control-Allow-Private-Network", "true");
  web.sendHeader("Cache-Control", "no-store");
}
// hoi truoc (preflight) cua Chrome / Android WebView khi trang ngoai goi vao mang noi bo 192.168.x.x
static void webPre() {
  web.sendHeader("Access-Control-Allow-Origin", "*");
  web.sendHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
  web.sendHeader("Access-Control-Allow-Headers", "*");
  web.sendHeader("Access-Control-Allow-Private-Network", "true");
  web.sendHeader("Access-Control-Max-Age", "600");
  web.send(204);
}
static void webCmd() {
  String a = web.arg("c");
  const char* res = handleCommand(a.c_str());
  cors();
  web.send(200, "text/plain; charset=utf-8", res);
}
static void webStatus() {
  char b[400];
  uint32_t now = millis();
  long jogLeft = (jogDir != 0 && (int32_t)(jogUntil - now) > 0) ? (long)(jogUntil - now) : 0;
  snprintf(b, sizeof(b),
           "{\"fw\":\"v2\",\"mode\":\"%s\",\"armed\":%d,\"hdg\":%.1f,\"tgt\":%.1f,\"rud\":%.1f,\"cmd\":%.1f,"
           "\"sog\":%.1f,\"hdgOk\":%d,\"imu\":%d,\"gps\":%d,\"motor\":%d,\"jog\":%ld,\"lock\":%d,\"lim\":%.0f,\"alarm\":\"%s\"}",
           apMode == AP_AUTO ? "AUTO" : "STBY", armed ? 1 : 0, yaw, targetHdg, rudderEst, rudderCmd,
           sogKn, headingTrusted() ? 1 : 0, imuOk ? 1 : 0, gpsFixOk ? 1 : 0, motorDir, jogLeft,
           (int32_t)(lockUntil - now) > 0 ? 1 : 0, RUDDER_LIMIT_DEG, alarmMsg);
  cors();
  web.send(200, "application/json", b);
}

// ============ WIFI / LED / NUT ============
static bool startWiFi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_OFF); delay(300);
  WiFi.mode(WIFI_AP); delay(300);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  bool ok = WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL, 0, MAX_CLIENTS);
  if (ok) {
    if (LOW_TX_POWER) WiFi.setTxPower(WIFI_POWER_15dBm);
    Serial.printf("# WiFi DA PHAT: %s / %s | TCP %s:%u | Web http://%s\r\n", AP_SSID, AP_PASS,
                  WiFi.softAPIP().toString().c_str(), TCP_PORT, WiFi.softAPIP().toString().c_str());
  } else Serial.println("# LOI: khong phat duoc WiFi, se thu lai...");
  return ok;
}
static void updateLed() {
  static uint32_t t = 0; static bool s = false;
  if (apOk && countClients() > 0 && apMode == AP_STBY) { digitalWrite(LED_PIN, HIGH); return; }
  uint32_t half = !apOk ? 80 : (apMode == AP_AUTO ? 150 : 500);
  if (millis() - t >= half) { t = millis(); s = !s; digitalWrite(LED_PIN, s); }
}
static void buttonTask(uint32_t now) {
  static uint32_t lowSince = 0;
  if (digitalRead(STBY_BUTTON_PIN) == LOW) {
    if (lowSince == 0) lowSince = now;
    if (now - lowSince > 50 && (apMode == AP_AUTO || jogDir != 0)) {
      apMode = AP_STBY; wantDir = 0; jogDir = 0; setAlarm("Nut STANDBY");
    }
  } else lowSince = 0;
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

void setup() {
  // Dua chan motor ve LOW ngay lap tuc
  pinMode(MOTOR_PIN_A, OUTPUT); digitalWrite(MOTOR_PIN_A, LOW);
  pinMode(MOTOR_PIN_B, OUTPUT); digitalWrite(MOTOR_PIN_B, LOW);
  if (DISABLE_BROWNOUT) WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  pinMode(LED_PIN, OUTPUT);
  pinMode(STBY_BUTTON_PIN, INPUT_PULLUP);
  if (USE_LIMIT_SWITCHES) { pinMode(LIMIT_PORT_PIN, INPUT_PULLUP); pinMode(LIMIT_STBD_PIN, INPUT_PULLUP); }
  Serial.begin(115200);

  if (MOTOR_MODE == MOTOR_IN1_IN2) { ledcAttach(MOTOR_PIN_A, MOTOR_PWM_HZ, 8); ledcAttach(MOTOR_PIN_B, MOTOR_PWM_HZ, 8); }
  else ledcAttach(MOTOR_PIN_A, MOTOR_PWM_HZ, 8);
  motorOutput(0);

  for (int i = 0; i < 6; i++) { digitalWrite(LED_PIN, i & 1 ? LOW : HIGH); delay(150); }
  digitalWrite(LED_PIN, LOW);
  delay(800);

  Serial.println();
  Serial.println("# ESP32 GPS + AIS + MAY LAI v2");
  Serial.printf("# Ly do khoi dong: %s\r\n", resetText(esp_reset_reason()));

  Wire.begin(IMU_SDA, IMU_SCL);
  Wire.setClock(400000);
  imuOk = imuInit();
  if (imuOk) {
    bool cal = calibrateGyro();
    Serial.printf("# IMU OK | hieu chuan gyro: %s | bias=%.3f dps\r\n", cal ? "OK" : "KHONG DAT (de tau yen roi bam CAL)", gyroBias);
  } else Serial.println("# IMU KHONG TIM THAY (kiem tra day SDA=D21, SCL=D22, VCC, GND)");

  apOk = startWiFi();
  nmeaServer.begin();
  nmeaServer.setNoDelay(true);
  web.on("/cmd", HTTP_OPTIONS, webPre);       // phai dang ky truoc cac trang HTTP_ANY
  web.on("/status", HTTP_OPTIONS, webPre);
  web.on("/", webRoot);
  web.on("/cmd", webCmd);
  web.on("/status", webStatus);
  web.begin();

  GPSSerial.setRxBufferSize(1024);
  AISSerial.setRxBufferSize(1024);
  GPSSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  AISSerial.begin(AIS_BAUD, SERIAL_8N1, AIS_RX, AIS_TX);
}

void loop() {
  uint32_t now = millis();
  acceptClients();
  readClientCommands();
  readSerialCommands();
  pollPort(gps);
  pollPort(ais);
  web.handleClient();
  imuTask(now);
  controlTask(now);
  motorTask(now);
  buttonTask(now);
  updateLed();

  static uint32_t lastRetry = 0;
  if (!apOk && now - lastRetry >= 5000) { lastRetry = now; apOk = startWiFi(); if (apOk) web.begin(); }

  static uint32_t lastOut = 0;
  if (now - lastOut >= 1000) {
    lastOut = now;
    char body[100];
    if (headingTrusted()) { snprintf(body, sizeof(body), "HCHDT,%.1f,T", yaw); sendSentence(body); }
    // PAPS,che do,huong,huong dat,banh lai,dong co mo,canh bao,motor L/R/S,IMU,phien ban
    snprintf(body, sizeof(body), "PAPS,%s,%.1f,%.1f,%.1f,%d,%d,%c,%d,2",
             apMode == AP_AUTO ? "AUTO" : "STBY", yaw, targetHdg, rudderEst, armed ? 1 : 0, alarmMsg[0] ? 1 : 0,
             motorDir > 0 ? 'R' : motorDir < 0 ? 'L' : 'S', imuOk ? 1 : 0);
    sendSentence(body);
  }

  static uint32_t lastStatus = 0;
  if (now - lastStatus >= 10000) {
    lastStatus = now;
    Serial.printf("# WiFi:%s | May noi WiFi:%d | Client TCP:%d | GPS ok:%lu loi:%lu | AIS ok:%lu loi:%lu\r\n",
                  apOk ? "BAT" : "LOI", WiFi.softAPgetStationNum(), countClients(),
                  (unsigned long)gps.ok, (unsigned long)gps.bad, (unsigned long)ais.ok, (unsigned long)ais.bad);
    Serial.printf("# LAI:%s dong co:%s | huong:%.1f%s dat:%.1f banhlai:%.1f | sog:%.1f cog:%.1f | IMU:%s bias:%.3f | %s\r\n",
                  apMode == AP_AUTO ? "AUTO" : "STBY", armed ? "BAT" : "TAT", yaw, headingTrusted() ? "" : "(chua tin)",
                  targetHdg, rudderEst, sogKn, cogDeg, imuOk ? "OK" : "LOI", gyroBias, alarmMsg);
  }
}
