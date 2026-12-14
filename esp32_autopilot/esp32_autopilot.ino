/*
  ESP32 - Cau noi GPS/AIS qua WiFi + MAY LAI TU DONG (v4.9)

  v4.9: HUONG CON QUAY CHO UNG DUNG - $HCHDT gui ca khi tau cham / dung: con quay giu huong toi 30 phut ke tu lan doi chieu
        cuoi (GPS khi tau chay thang tren 1,5 kn, hoac dat tay bang lenh HDG,<do> - vd theo la ban tay luc neo o ben).
        $PAPS them 2 truong: nguon huong (G GPS / Q con quay giu / T dat tay / - chua co) va so giay tu lan doi chieu cuoi;
        /status them "hs", "hAge". AUTO rieng cua ESP32 (trang web) van can GPS trong 30 s. Mat con quay thi bo huong.

  v4.8: CON QUAY de nhan hon - nhan moi chip ho MPU/ICM o 0x68/0x69 (ICM-20602, ICM-2060x/2068x, MPU-6050/6500/9250,
        chip nhai co WHO_AM_I la) neu ghi/doc duoc thanh ghi va so lieu con quay co cap nhat; chua co / mat con quay thi
        5 giay tu do lai (sua day khong can khoi dong lai). Lenh IMU (nut "Kiem tra con quay" tren trang web) bao chip
        gi, dia chi, toc do quay. I2C 100 kHz cho day dai. Dong trang thai: IMU:OK / LOI(khong thay) / LOI(chip 0x..).

  v4.7: TRAM CHUYEN TIEP (hardware/esp32_chuyentiep) - phao tha giua tau va cac phao camera o xa. Tau nghe goi R cua tram
        (vi tri, pin tram + vi tri, anh cua phao xa), tu giao cho tram phao nao tau khong nghe ro (goi Q), gui lenh va xin
        anh qua tram (goi E, L). Tau khong tra loi phao dang giao cho tram (khong dung do). $PHTPR (tram), $PHTPB them
        truong 17 = so tram dang chuyen (0: truc tiep). /phao co "relays". Lenh PHAO,<so phao>,... nhu cu (tu di qua tram).

  v4.6: PHAO CAMERA XA HON - voi phao v1.1: khi song qua yeu cho anh ro thi xin "anh xa" (xam 160x120 <= 1,5 KB) o SF11-12
        -> thay anh tu ~8-9 km len ~11-12 km cung anten; tra loi phao (goi C, K) o SF cao hon: anten tau loi hon thi tram
        phai giam cong suat (giu 25 mW ERP) nen chieu tau -> phao yeu hon (~1 dB voi anten 5 dBi, ~4 dB voi 8 dBi);
        gui anh hong thi lan sau cham hon 1 bac SF. Phao v1.0 van chay nhu cu. /phao.jpg?b=1&n=12&t=1 (anh xa).

  v4.5: TRAM THU PHAO CAMERA - gan them module LoRa SX1262 (SCK 14, MISO 35, MOSI 13, NSS 5, BUSY 39, NRESET 4) de nhan vi
        tri va anh tu phao camera (hardware/esp32_phao). 920-923 MHz, <= 25 mW ERP, nghe truoc khi phat. Lenh PHAO xem cac
        phao; PHAO,1,CHUP chup ngay; PHAO,1,NEO dat cho tha; PHAO,1,TAT tat bao dong; PHAO,1,ANH,10 chu ky anh (phut);
        PHAO,1,LECH,150 bao dong khi phao lech qua 150 m. /phao (JSON), /phao.jpg?b=1&n=12 (anh). Khong co module: tu tat.

  v4.4: cong AIS (D16) TU DO TOC DO (38400, 4800, 9600, 115200, 19200, 57600) - noi duoc may AIS / may dinh vi co AIS
        bat ky (vd Shunhang SH-788A), nho toc do lan sau. Bao "# AIS: ..." moi phut: so ban tin tau khac, tau minh co dang
        phat khong (cau VDO) va MMSI tau minh. Cau vi tri ($..RMC/GGA...) cua may AIS chi chuyen tiep khi GPS rieng
        cua ESP32 mat tin hieu (khoi lan hai GPS). Lenh AIS xem, AIS,4800 dat co dinh, AIS,AUTO tu do; AISTX,<cau NMEA>
        gui mot cau xuong may AIS (D17) - vd thu cau chuan $ECSSD (ten tau, ho hieu).

  v4.3.1: lenh GNSS tra loi du: loai chip u-blox (doc UBX-MON-VER: ROM/FWVER, cac he chip co), chip nhan / tu choi lenh
        nao, so ve tinh tung he, "chua dinh vi" khi chua co vi tri. GNSS,BD: uu tien BeiDou (u-blox M8 chi chay GPS cung
        GLONASS HOAC BeiDou - o Viet Nam BeiDou thuong nhieu ve tinh hon, can anten bat duoc 1561 MHz); GNSS,GLO: uu tien
        GLONASS; GNSS,1: tu dong (giu he dang co, them he); GNSS,0: tat. Bao so ve tinh luc 25 s va 2 phut sau khi bat.

  v4.3: GPS bat THEM he ve tinh va CHE DO TAU BIEN (moi lan bat nguon, sau khi doi len 115200 baud):
        u-blox M8: GPS + Galileo + GLONASS (+QZSS, SBAS) - M8 chi chay GPS/Galileo cung BeiDou HOAC GLONASS;
        u-blox M9/M10: GPS + GLONASS + Galileo + BeiDou + QZSS; MTK/Quectel L76: GPS + GLONASS + Galileo
        (L76 khong chay BeiDou cung GLONASS/Galileo); CASIC ATGM336H/L76K: GPS + BeiDou + GLONASS.
        Chi THEM he, khong bo he dang co -> khong bao gio it ve tinh hon. Che do tau bien: u-blox dynModel Sea,
        CASIC $PCAS11,4 (chip nao khong hieu thi bo qua). Dong "# GPS: ve tinh ..." tren cong USB, /status co
        sats, hdop, gnss. Lenh GNSS,0 tat phan nay (GNSS,1 bat lai).

  v4.2: toc do banh lai RIENG HAI CHIEU (RSPD,phai,trai). May lai that thuong be mot chieu nhanh, mot chieu cham;
        dem chung mot toc do thi goc lai uoc tinh troi dan ve mot phia. Ung dung Hai Trinh 4.5 do bang buoc
        "Do vong lai tu dong" (hai dau het lai lam moc) roi gui RSPD,R,L + RLAG; khi lai con tu hoc va gui lai.

  v4.1: GPS 5 lan/giay - tu do toc do cong GPS, doi len 115200 baud va 5 lan/giay (u-blox, MTK/Quectel, ATGM336H).
        GPS nao khong nhan lenh thi giu nguyen. Xem dong "# GPS: ..." tren cong USB.
  Huong mui tau = gyro ICM-20602 (tich phan) hieu chinh bang COG cua GPS.
    v4: so COG voi huong cua 0,7 giay truoc (GPS tre) va tu hoc sai so gyro khi tau chay thang.
  Banh lai khong co cam bien: vi tri duoc UOC LUONG bang thoi gian motor chay (v4: bo 40 ms dau moi lan motor khoi dong).
    Co the gan bien tro goc lai (USE_RUDDER_POT) vao GPIO34 de biet goc lai that.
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
  v4:
  RUD,do          GIU GOC LAI: ESP32 tu chay motor toi goc nay (vong 50 lan/giay). Ung dung Hai Trinh 3.6 gui 5 lan/giay
                  khi AUTO/NAV; mat lenh qua 1,5 giay thi dung motor. Tra loi "OK RUD <goc lai> <L|R|S> [toc do quay do/giay]".
  RSPD,do/giay[,trai]  toc do banh lai phai[,trai] (luu vao bo nho; mot so = ca hai chieu) · RLIM,do  gioi han goc lai (5..45)
                  RLAG,ms  tre khoi dong motor (0..200)
  RCAL,P|C|S      (co bien tro) ghi diem het trai / giua / het phai
  GNSS[,0|1|BD|GLO]  (v4.3) xem chip GPS, so ve tinh tung he / tat, tu dong, uu tien BeiDou, uu tien GLONASS
  AIS[,baud|AUTO] · AISTX,<cau>  (v4.4) cong may AIS: xem, dat toc do / gui mot cau NMEA xuong may AIS
  PHAO[,so,CHUP|NEO|TAT|ANH,phut|LECH,m]  (v4.5, v4.6 anh xa) phao camera qua LoRa
  Tau gui lai: $HCHDT (huong) + $TIROT (toc do quay, do/phut) 10 lan/giay, $PAPS (trang thai), $PAPR (tra loi lenh); web /status (JSON).

  Ung dung Hai Trinh 3.4/3.5: bam AUTO/NAV tren ung dung thi ung dung gui LEFT/RIGHT/STOP 5 lan/giay theo goc lai ao.
  Ung dung Hai Trinh 3.6 + ESP32 v4: ung dung gui RUD (goc lai muon co), ESP32 giu goc lai; ung dung dung con quay ($TIROT).
  AN TOAN: mac dinh TAT dong co khi bat nguon, phai gui ON (nut "MO DONG CO").
           Nut STANDBY tren tau (D27 noi GND) = dung motor + TAT dong co, ung dung tu ve STBY.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Preferences.h>
#include <SPI.h>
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

const uint32_t GPS_BAUD = 9600;              // toc do cong thu truoc (GPS moi thuong 9600)
const int GPS_RX = 25;
const int GPS_TX = 26;
const uint8_t  GPS_RATE_HZ = 5;              // v4.1: 5 lan/giay (u-blox, MTK/Quectel, ATGM336H/CASIC). 1 = de nguyen GPS
const uint32_t GPS_FAST_BAUD = 115200;       // 5 lan/giay day hon 9600 baud -> doi cong GPS len 115200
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
const float RUDDER_LIMIT_DEF = 25.0f;        // gioi han mem (doi bang lenh RLIM, luu bo nho)
const float RUDDER_CMD_MAX   = 20.0f;
const float RUDDER_RATE_DEF  = 6.0f;         // TOC DO BANH LAI do/giay o MOTOR_DUTY (ung dung 3.6 tu gui RSPD theo cai dat goc lai ao)
const uint16_t MOTOR_LAG_DEF = 40;           // ms motor can de bat dau quay that (khong cong vao goc lai uoc tinh)
const float RUD_START_DEG = 1.0f;            // RUD: lech hon muc nay moi chay motor
const float RUD_STOP_DEG  = 0.3f;            // RUD: con lech it hon muc nay thi dung
const uint32_t RUD_TIMEOUT_MS = 1500;        // RUD: mat lenh qua lau -> dung motor, giu banh lai
const bool USE_RUDDER_POT = false;           // co bien tro goc lai (3,3V - GPIO34 - GND) thi doi thanh true roi RCAL,P / RCAL,C / RCAL,S
const int  RUDDER_POT_PIN = 34;
const uint32_t GPS_LAG_MS = 700;             // COG cua GPS 1 lan/giay tre khoang nay so voi huong that (5 lan/giay: 400 ms)
const float GYRO_LEARN = 0.002f;             // muc tu hoc sai so gyro moi giay (khi chay thang)
const float TURN_RATE_DPS = 3.0f;            // AUTO cua ESP32: doi huong toi da 3 do/giay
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
const float GPS_TAU_S = 9.5f;                // huong gyro keo dan ve COG voi hang so thoi gian nay (chay thang; dang quay: x3,5)
const uint32_t HEADING_TIMEOUT_MS = 30000;   // qua thoi gian nay khong co COG tot -> STANDBY
const uint32_t HDG_HOLD_MS = 30UL * 60 * 1000;   // v4.9: con quay giu huong (gui $HCHDT) khi tau cham / dung, toi da 30 phut
                                                 // ke tu lan doi chieu cuoi (GPS hoac dat tay). AUTO cua ESP32 van can GPS trong 30 s.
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
uint32_t lastGpsCorrMs = 0, lastCogMs = 0;
uint32_t hdgRefMs = 0; char hdgRef = 0;          // v4.9: lan doi chieu huong cuoi: 'G' GPS (tau chay), 'T' dat tay (lenh HDG)
// GPS 5 lan/giay: tu do toc do cong, doi cong + tan so (v4.1)
enum GpsSt { G_SCAN, G_SWITCH, G_VERIFY, G_GNSS, G_MEASURE, G_RUN };   // G_GNSS (v4.3): cho GPS doi he ve tinh xong
GpsSt gpsSt = G_SCAN;
const uint32_t GPS_BAUDS[] = {9600, 115200, 38400, 57600, 19200, 4800};
uint8_t gpsBaudI = 0;
uint32_t gpsBaud = 9600, gpsPrevBaud = 9600, gpsT0 = 0, gpsLineMs = 0, gpsLines = 0, gpsRmc = 0, gpsRmc0 = 0;
float gpsHz = 0;
bool gpsCfgDone = false;
// v4.3: he ve tinh + che do tau bien
uint8_t gnssMode = 1;                        // bo nho "gnss": 0 tat, 1 tu dong, 2 uu tien BeiDou, 3 uu tien GLONASS (lenh GNSS,...)
const char* const GNSS_MODE[4] = {"tat", "tu dong", "uu tien BeiDou", "uu tien GLONASS"};
uint32_t gnssT = 0;                          // luc gui lenh he ve tinh (0 = chua gui)
uint8_t gnssReported = 0;                    // da bao lan 25 s (1), lan 2 phut (2)
struct GnssView { uint8_t n, cur; uint32_t t, t0; };
GnssView gnssView[5];                        // so ve tinh thay: GPS, GLONASS, Galileo, BeiDou, QZSS
const char* const GNSS_NAME[5] = {"GPS", "GLONASS", "Galileo", "BeiDou", "QZSS"};
const char* const GNSS_AB[5] = {"GP", "GL", "GA", "BD", "QZ"};
uint8_t gpsSats = 0; float gpsHdop = 0; uint32_t gpsGgaMs = 0;
int8_t ubxNav5 = -1, mtk353 = -1;            // tra loi cua chip: -1 chua, 0 tu choi, 1 nhan
uint8_t ubxValOk = 0, ubxValNak = 0, ubxGnssOk = 0, ubxGnssNak = 0;
char ubxVer[110] = "";                       // UBX-MON-VER: phien ban chip u-blox
// v4.4: cong AIS tu do toc do
const uint32_t AIS_BAUDS[] = {38400, 4800, 9600, 115200, 19200, 57600};
uint32_t aisBaud = AIS_BAUD, aisSaved = 0, aisT0 = 0, aisLines = 0, aisLineMs = 0, aisVdm = 0, aisVdm0 = 0, aisVdoMs = 0, aisMmsi = 0, aisDrop = 0, aisRepT = 0;
uint8_t aisBi = 0; bool aisLock = false, aisAuto = true; float aisPerMin = 0;
uint8_t gnssBefore = 0;
struct Phao; struct PAnh; struct Relay;      // phao camera, tram chuyen tiep (dinh nghia o phan LoRa)
// Arduino IDE / arduino-cli tu chen khai bao moi ham len truoc ham dau tien cua tep: kieu dung trong tham so ham va tham so
// mac dinh phai khai bao o day (truoc ham dau tien), neu khong may dung bao loi "does not name a type" / "default argument given".
static void sxBusy(uint32_t ms = 30);
static void sx(uint8_t op, const uint8_t* a, uint8_t na, const uint8_t* d = nullptr, uint8_t nd = 0, uint8_t* r = nullptr, uint8_t nr = 0);
static int aisText(char* b, size_t n);                     // he ve tinh thay truoc khi gui lenh (bit: 1 GPS, 2 GLONASS, 4 Galileo, 8 BeiDou, 16 QZSS)
uint8_t gpsRateHz = GPS_RATE_HZ;             // lan khoi dong truoc bi loi (treo, watchdog): tam giu nguyen GPS cho chac
float targetHdg = 0, rudderEst = 0, rudderCmd = 0, iTerm = 0;
int wantDir = 0, motorDir = 0, jogDir = 0;
// v4
Preferences prefs;
float rudLimit = RUDDER_LIMIT_DEF, rudRate = RUDDER_RATE_DEF, rudRateL = RUDDER_RATE_DEF, gyroCorr = 0, cmdHdg = 0;   // rudRate: be PHAI, rudRateL: be TRAI (v4.2)
uint16_t motorLagMs = MOTOR_LAG_DEF;
bool rudMode = false;                        // dang giu goc lai theo lenh RUD cua ung dung
float rudTarget = 0;
uint32_t rudCmdMs = 0;
int potPort = -1, potMid = -1, potStbd = -1;
float yawHist[16]; uint32_t yawHistT = 0; uint8_t yawHistI = 0;   // huong 100 ms/lan trong 1,6 giay qua
uint32_t jogUntil = 0, motorOnSince = 0, lockUntil = 0;
uint8_t imuAddr = 0x68;
uint8_t imuFail = 0;
char alarmMsg[48] = "";

static const char* resetText(esp_reset_reason_t r);   // khai bao truoc (dinh nghia o duoi)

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

// ---- bien tro goc lai (tuy chon) ----
static bool potCal() { return USE_RUDDER_POT && potPort >= 0 && potMid >= 0 && potStbd >= 0 && potPort != potMid && potStbd != potMid; }
static float potPortDeg = 35, potStbdDeg = 35;
static float potAngle() {
  static float f = -1;
  int raw = analogRead(RUDDER_POT_PIN);
  f = (f < 0) ? raw : f + 0.25f * (raw - f);
  bool stbdSide = (potStbd > potMid) ? (f >= potMid) : (f <= potMid);
  if (stbdSide) return (f - potMid) / (float)(potStbd - potMid) * potStbdDeg;
  return -(f - potMid) / (float)(potPort - potMid) * potPortDeg;
}

static void motorTask(uint32_t now) {
  static uint32_t last = 0;
  if (last == 0) last = now;
  float dt = (now - last) / 1000.0f;
  last = now;
  if (dt > 0.2f) dt = 0.2f;

  if (potCal()) rudderEst = potAngle();        // co bien tro: goc lai that
  else if (motorDir != 0 && now - motorOnSince >= motorLagMs) {   // uoc luong: bo khoang motor moi khoi dong (chua quay that)
    rudderEst += motorDir * (motorDir > 0 ? rudRate : rudRateL) * dt;   // v4.2: moi chieu mot toc do
    if (rudderEst > rudLimit + 5) rudderEst = rudLimit + 5;
    if (rudderEst < -rudLimit - 5) rudderEst = -rudLimit - 5;
  }
  if (limitPort()) rudderEst = -rudLimit;
  if (limitStbd()) rudderEst = rudLimit;

  // RUD: mat lenh tu ung dung qua lau -> dung motor, giu banh lai tai cho
  if (rudMode && now - rudCmdMs > RUD_TIMEOUT_MS) { rudMode = false; wantDir = 0; setAlarm("Mat lenh RUD - da dung motor"); }
  // giu goc lai (RUD cua ung dung hoac AUTO cua ESP32): chay toi khi con lech < RUD_STOP_DEG
  if (rudMode || apMode == AP_AUTO) {
    float df = rudTarget - rudderEst;
    if (wantDir == 0) { if (fabsf(df) > RUD_START_DEG) wantDir = df > 0 ? 1 : -1; }
    else if (fabsf(df) < RUD_STOP_DEG || df * wantDir < 0) wantDir = 0;
  } else wantDir = 0;

  int d = 0;
  if (jogDir != 0) {
    if (now < jogUntil) d = jogDir; else jogDir = 0;
  } else if (rudMode || apMode == AP_AUTO) {
    d = wantDir;
  }
  if (!armed || now < lockUntil) d = 0;
  if (d > 0 && (rudderEst >= rudLimit || limitStbd())) d = 0;
  if (d < 0 && (rudderEst <= -rudLimit || limitPort())) d = 0;
  uint32_t maxRun = MAX_RUN_MS;               // het trai -> het phai mat bao lau + 1,5 s
  float rMin = rudRate < rudRateL ? rudRate : rudRateL;
  uint32_t full = (uint32_t)(2.0f * rudLimit / (rMin > 0.5f ? rMin : 0.5f) * 1000.0f) + 1500;
  if (full > maxRun) maxRun = full;
  if (d != 0 && motorDir == d && (now - motorOnSince) > maxRun) {
    d = 0; lockUntil = now + 3000; setAlarm("Motor chay qua lau");
  }
  // dao chieu: motor phai dung du REVERSE_PAUSE_MS roi moi quay chieu kia (ca khi vua dung o chu ky truoc)
  static int lastRunDir = 0; static uint32_t lastOffMs = 0;
  if (d != 0 && motorDir != 0 && d != motorDir) d = 0;
  if (d != 0 && motorDir == 0 && d == -lastRunDir && now - lastOffMs < REVERSE_PAUSE_MS) d = 0;
  if (d != motorDir) {
    if (motorDir != 0) { lastRunDir = motorDir; lastOffMs = now; }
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
// v4.8: khong doi dung WHO_AM_I = 0x12 nua. Module ban ngoai thi truong nhieu khi la chip nhai / chip ho khac (vd in
// "ICM-20602" ma WHO_AM_I = 0x2E). Nhan moi chip tra loi o 0x68/0x69 neu no CHAY DUNG kieu MPU/ICM: ghi roi doc lai
// duoc thanh ghi cau hinh va so lieu con quay co thay doi. Chip khac kieu (vd Bosch BMI) khong qua duoc buoc nay.
uint8_t imuWho = 0;                   // WHO_AM_I doc duoc lan gan nhat
uint8_t imuWhy = 1;                   // 0 dung duoc · 1 khong co chip tra loi · 2 co tra loi nhung khong doc duoc con quay
uint8_t imuSeen = 0;                  // dia chi chip tra loi gan nhat (0x68 / 0x69)
static const char* imuName(uint8_t w) {
  switch (w) {
    case 0x12: return "ICM-20602";  case 0x11: return "ICM-20600";  case 0xAC: return "ICM-20601";
    case 0xAF: return "ICM-20608";  case 0xAE: return "ICM-20608-D"; case 0xA6: return "ICM-20609";
    case 0x98: return "ICM-20689";  case 0x20: return "ICM-20690";  case 0xA9: return "IAM-20680";
    case 0x68: return "MPU-6050";   case 0x70: return "MPU-6500";   case 0x71: return "MPU-9250";
    case 0x73: return "MPU-9255";   case 0x19: return "MPU-6886";
    default:   return "chip la";
  }
}
static bool imuInit(bool loud) {
  const uint8_t addrs[2] = {0x68, 0x69};
  imuWhy = 1;
  for (int i = 0; i < 2; i++) {
    imuAddr = addrs[i];
    uint8_t who = 0;
    if (!readRegs(0x75, &who, 1)) continue;          // khong co gi tra loi o dia chi nay
    imuSeen = imuAddr;
    writeReg(0x6B, 0x80); delay(100);   // reset
    writeReg(0x6B, 0x01); delay(50);    // thuc day, clock tu dong
    readRegs(0x75, &who, 1);            // doc lai khi chip da thuc
    imuWho = who;
    writeReg(0x6C, 0x00);
    writeReg(0x1A, 0x03);               // loc so gyro ~41Hz
    writeReg(0x19, 9);                  // 100Hz
    writeReg(0x1B, 0x08);               // +-500 dps
    writeReg(0x1C, 0x00);
    delay(50);
    uint8_t c[3] = {0, 0, 0};
    bool regsOk = readRegs(0x19, c, 3) && c[0] == 9 && (c[1] & 0x07) == 0x03 && (c[2] & 0x18) == 0x08;
    bool live = false;                  // so lieu con quay co cap nhat (dung yen van co nhieu vai don vi)
    for (int k = 0; k < 5 && !live; k++) {
      uint8_t g[6];
      if (readRegs(0x43, g, 6)) for (int j = 0; j < 6; j++) if (g[j] != 0x00 && g[j] != 0xFF) live = true;
      if (!live) delay(10);
    }
    if (loud) Serial.printf("# IMU 0x%02X WHO_AM_I=0x%02X (%s) | thanh ghi: %s | so lieu: %s\r\n", imuAddr, who, imuName(who),
                            regsOk ? "OK" : "SAI", live ? "OK" : "khong doi");
    if (regsOk && live) { imuWhy = 0; return true; }
    imuWhy = 2;
  }
  return false;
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
// v4.8: tim / do lai con quay - luc khoi dong, lenh IMU, va tu dong khi chua co (cam lai khong can khoi dong lai ESP32).
// Mat ~0,2 s (+1,5 s hieu chuan): chi goi khi motor dung.
uint32_t imuTryMs = 0;
static bool imuAttach(bool loud) {
  if (!imuInit(loud)) return false;
  imuOk = true; imuFail = 0;
  bool cal = calibrateGyro();
  Serial.printf("# IMU OK: %s (WHO_AM_I=0x%02X, dia chi 0x%02X) | hieu chuan gyro: %s | bias=%.3f dps\r\n", imuName(imuWho), imuWho, imuAddr,
                cal ? "OK" : "KHONG DAT (de tau yen roi bam CAL)", gyroBias);
  if (!strcmp(alarmMsg, "Mat IMU")) alarmMsg[0] = 0;
  return true;
}
static void imuRetryTask(uint32_t now) {
  if (imuOk || now - imuTryMs < (imuWhy == 2 ? 60000UL : 5000UL)) return;   // chip la khong dung duoc: 1 phut moi thu lai
  imuTryMs = now;
  if (motorDir == 0 && jogDir == 0 && !rudMode && apMode != AP_AUTO) imuAttach(false);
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
    if (++imuFail > 25) { imuOk = false; headingValid = false; hdgRef = 0; setAlarm("Mat IMU"); if (apMode == AP_AUTO) { apMode = AP_STBY; wantDir = 0; } }
    return;
  }
  imuFail = 0;
  float dps = ((int16_t)((b[0] << 8) | b[1])) / GYRO_LSB_PER_DPS - gyroBias;
  float rate = GYRO_SIGN * dps + gyroCorr;     // gyroCorr: sai so tu hoc theo COG (v4)
  if (fabsf(rate) < 0.08f) rate = 0;
  yawRate = rate;
  yawRateF += 0.2f * (rate - yawRateF);
  if (headingValid) yaw = wrap360(yaw + rate * dt);
  if (now - yawHistT >= 100) { yawHistT = now; yawHist[yawHistI++ & 15] = yaw; }
}
// huong cua ms mili giay truoc (toi da 1,5 s)
static float yawAt(uint32_t ms) {
  uint8_t k = (uint8_t)(ms / 100); if (k > 15) k = 15;
  return yawHist[(uint8_t)(yawHistI - 1 - k) & 15];
}

// ============ GPS: so ve tinh theo he (GSV), dang dung + HDOP (GGA), tra loi lenh (v4.3) ============
static int gnssIdx(const char* t) {          // t: 2 ky tu talker
  if (t[0] == 'G' && t[1] == 'P') return 0;
  if (t[0] == 'G' && t[1] == 'L') return 1;
  if (t[0] == 'G' && t[1] == 'A') return 2;
  if ((t[0] == 'G' && t[1] == 'B') || (t[0] == 'B' && t[1] == 'D')) return 3;
  if ((t[0] == 'G' || t[0] == 'P') && t[1] == 'Q') return 4;
  return -1;
}
static const char* nmeaField(const char* line, int k) {   // con tro toi truong thu k (sau dau phay thu k)
  const char* p = line;
  for (int i = 0; i < k && p; i++) { p = strchr(p, ','); if (p) p++; }
  return p;
}
static void onGpsInfo(const char* line) {
  uint32_t now = millis();
  if (!strncmp(line + 3, "GSV", 3)) {
    int k = gnssIdx(line + 1); const char* f = nmeaField(line, 3);
    if (k < 0 || !f) return;
    GnssView& v = gnssView[k]; int n = atoi(f);
    if (now - v.t0 > 2000) { v.n = v.cur; v.cur = 0; v.t0 = now; }   // NMEA 4.11: moi tin hieu mot nhom GSV -> lay lon nhat
    if (n > v.cur) v.cur = (uint8_t)n;
    if (v.cur > v.n) v.n = v.cur;
    v.t = now;
  } else if (!strncmp(line + 3, "GGA", 3)) {
    const char* f7 = nmeaField(line, 7), *f8 = nmeaField(line, 8);
    if (f7 && f8) { gpsSats = (uint8_t)atoi(f7); gpsHdop = (float)atof(f8); gpsGgaMs = now; }
  } else if (!strncmp(line, "$PMTK001,353,", 13)) mtk353 = line[13] == '3' ? 1 : 0;
}
// tin UBX tu chip u-blox: ACK-ACK / ACK-NAK (chip co nhan lenh khong), MON-VER (loai chip, phien ban firmware)
static void ubxMsg(uint8_t cls, uint8_t id, const uint8_t* p, uint16_t n) {
  if (cls == 0x05 && n >= 2 && p[0] == 0x06 && gnssT) {
    bool ack = id == 0x01;
    if (p[1] == 0x24) ubxNav5 = ack;
    else if (p[1] == 0x3E) { if (ack) ubxGnssOk++; else ubxGnssNak++; }
    else if (p[1] == 0x8A) { if (ack) ubxValOk++; else ubxValNak++; }
  } else if (cls == 0x0A && id == 0x04 && n >= 40) {
    char e[31]; memcpy(e, p, 30); e[30] = 0;
    int w = snprintf(ubxVer, sizeof ubxVer, "%s", e);
    for (uint16_t o = 40; o + 30 <= n && w < (int)sizeof ubxVer - 2; o += 30) {
      memcpy(e, p + o, 30); e[30] = 0;
      if (!strncmp(e, "FWVER=", 6) || !strncmp(e, "MOD=", 4) || strchr(e, ';')) w += snprintf(ubxVer + w, sizeof ubxVer - w, " %s", e);
    }
  }
}
static void ubxScan(uint8_t c) {
  static uint8_t st = 0, cls = 0, id = 0, ca = 0, cb = 0, pl[320];
  static uint16_t len = 0, n = 0;
  switch (st) {
    case 0: if (c == 0xB5) st = 1; break;
    case 1: st = c == 0x62 ? 2 : c == 0xB5 ? 1 : 0; break;
    case 2: cls = c; ca = c; cb = ca; st = 3; break;
    case 3: id = c; ca += c; cb += ca; st = 4; break;
    case 4: len = c; ca += c; cb += ca; st = 5; break;
    case 5: len |= (uint16_t)c << 8; ca += c; cb += ca; n = 0; st = len > 600 ? 0 : len ? 6 : 7; break;
    case 6: if (n < sizeof pl) pl[n] = c; n++; ca += c; cb += ca; if (n >= len) st = 7; break;
    case 7: st = c == ca ? 8 : 0; break;
    default: st = 0; if (c == cb) ubxMsg(cls, id, pl, len < sizeof pl ? len : sizeof pl);
  }
}
// "GPS 9 + GLONASS 7 + BeiDou 12 | dang dung 18, HDOP 0.8" (dai: ten day du; ngan: cho /status)
static int gnssText(char* b, size_t n, bool full) {
  uint32_t now = millis(); int w = 0;
  for (int k = 0; k < 5 && w < (int)n; k++) {
    if (!gnssView[k].t || now - gnssView[k].t > 5000 || !gnssView[k].n) continue;
    w += snprintf(b + w, n - w, full ? "%s%s %u" : "%s%s%u", w ? (full ? " + " : " ") : "", full ? GNSS_NAME[k] : GNSS_AB[k], gnssView[k].n);
  }
  if (!w && n) b[0] = 0;
  if (full && w < (int)n) {
    if (gpsGgaMs && now - gpsGgaMs < 5000) w += gpsSats ? snprintf(b + w, n - w, " | dang dung %u, HDOP %.1f", gpsSats, gpsHdop)
                                                        : snprintf(b + w, n - w, " | chua dinh vi (ra cho thoang)");
    else w += snprintf(b + w, n - w, "%schua co GGA", w ? " | " : "");
  }
  return w;
}
static void gpsNmea(const char* body);
static uint8_t gnssMask(uint32_t age) {
  uint32_t now = millis(); uint8_t m = 0;
  for (int k = 0; k < 5; k++) if (gnssView[k].t && now - gnssView[k].t < age && gnssView[k].n) m |= 1 << k;
  return m;
}
// chip GPS nao, da nhan / tu choi lenh nao
static int gnssAckText(char* b, size_t n) {
  int w = 0;
  if (ubxVer[0]) w += snprintf(b + w, n - w, "chip u-blox %s | ", ubxVer);
  if (!gnssT) { w += snprintf(b + w, n - w, gnssMode ? "chua gui lenh he ve tinh (GPS chua len 115200 baud)" : "da tat phan them he ve tinh (GNSS,1 de bat)"); return w; }
  w += snprintf(b + w, n - w, "%s: ", GNSS_MODE[gnssMode]);
  if (ubxValOk) w += snprintf(b + w, n - w, "u-blox M9/M10 %s", ubxValNak ? "nhan mot phan" : "nhan");   // M8 cung tra NAK cho VALSET: chi tinh ACK
  else if (ubxGnssOk || ubxGnssNak || ubxNav5 >= 0)
    w += snprintf(b + w, n - w, "u-blox doi he ve tinh %s, che do tau bien %s",
                  ubxGnssOk && !ubxGnssNak ? "NHAN" : ubxGnssOk ? "nhan (khong co Galileo - firmware cu)" : ubxGnssNak ? "TU CHOI (firmware cu khong co Galileo)" : "?",
                  ubxNav5 == 1 ? "NHAN" : ubxNav5 == 0 ? "TU CHOI" : "?");
  else if (mtk353 >= 0) w += snprintf(b + w, n - w, "MTK/Quectel %s", mtk353 ? "nhan (khong co che do tau bien)" : "TU CHOI");
  else if (ubxValNak) w += snprintf(b + w, n - w, "u-blox M9/M10 TU CHOI");
  else w += snprintf(b + w, n - w, "chip khong tra loi (CASIC/ATGM336H: thay BeiDou la da nhan)");
  return w;
}
static void gnssReport() {
  char t[160]; gnssText(t, sizeof t, true);
  Serial.printf("# GPS: ve tinh: %s\r\n", t);
  // chip khong tra loi (CASIC) ma sau khi doi lai MAT he dang co: tra lai nhu cu (khong bao gio de it he hon truoc)
  uint8_t after = gnssMask(5000);
  if (gnssT && gnssBefore && (after & gnssBefore) != gnssBefore && !ubxGnssOk && !ubxGnssNak && ubxNav5 < 0 && !ubxValOk && mtk353 < 0) {
    int v = (gnssBefore & 1 ? 1 : 0) | (gnssBefore & 8 ? 2 : 0) | (gnssBefore & 2 ? 4 : 0);
    if (v) { char q[16]; snprintf(q, sizeof q, "PCAS04,%d", v); gpsNmea(q); GPSSerial.flush(); Serial.printf("# GPS: chip mat bot he ve tinh sau khi doi -> tra lai nhu cu ($PCAS04,%d)\r\n", v); }
  }
  char a[200]; gnssAckText(a, sizeof a);
  Serial.printf("# GPS: %s\r\n", a);
}
static void gpsSendGnss();

// ============ GPS (RMC) ============
static void onGpsLine(const char* line) {
  if (strlen(line) >= 7 && strncmp(line + 3, "RMC", 3) != 0) { onGpsInfo(line); return; }
  if (strlen(line) < 7) return;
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
    if (!headingValid) { yaw = cogDeg; headingValid = true; for (int k = 0; k < 16; k++) yawHist[k] = yaw; }
    else {
      // GPS tre: so COG voi huong cua luc do (khong thi luc quay se keo huong lui lai). Moi lan co COG keo mot phan,
      // tinh theo thoi gian giua hai lan (GPS 1 hay 5 lan/giay deu nhu nhau)
      uint32_t nowMs = millis();
      float dtG = lastCogMs ? (nowMs - lastCogMs) / 1000.0f : 1.0f;
      if (dtG < 0.05f) dtG = 0.05f;
      if (dtG > 2.0f) dtG = 2.0f;
      float err = imuOk ? wrap180(cogDeg - yawAt(gpsHz >= 3 ? 400 : GPS_LAG_MS)) : wrap180(cogDeg - yaw);
      bool straight = fabsf(yawRateF) < 1.0f;
      // v4.9: huong dat tay / con quay giu lau (chua doi chieu GPS > 30 s) lech nhieu -> lay ngay COG (chay thang), khong keo tu tu
      bool stale = hdgRef != 'G' || millis() - lastGpsCorrMs >= HEADING_TIMEOUT_MS;
      if (stale && straight && fabsf(err) > 10.0f) {
        yaw = cogDeg; for (int k = 0; k < 16; k++) yawHist[k] = yaw; err = 0;
      }
      float a = 1.0f - expf(-dtG / (straight ? GPS_TAU_S : GPS_TAU_S * 3.5f));
      yaw = wrap360(yaw + a * err);
      for (int k = 0; k < 16; k++) yawHist[k] = wrap360(yawHist[k] + a * err);
      if (imuOk && straight && sogKn >= 2.0f && fabsf(err) < 8.0f) {   // chay thang ma huong cu troi mot phia -> gyro sai so: tu sua
                                                          // (v4.9: lech lon la do huong goc sai, khong phai sai so con quay)
        gyroCorr += GYRO_LEARN * err * dtG;
        if (gyroCorr > 0.5f) gyroCorr = 0.5f;
        if (gyroCorr < -0.5f) gyroCorr = -0.5f;
      }
    }
    lastGpsCorrMs = millis();
    lastCogMs = lastGpsCorrMs;
    hdgRefMs = lastGpsCorrMs; hdgRef = 'G';
  }
}
static bool headingTrusted() {
  return imuOk && headingValid && (millis() - lastGpsCorrMs < HEADING_TIMEOUT_MS);
}
static bool headingShown() {                     // v4.9: co huong de gui ung dung (con quay giu toi 30 phut sau lan doi chieu cuoi)
  return imuOk && headingValid && hdgRef && (millis() - hdgRefMs < HDG_HOLD_MS);
}
static char headingState() {                     // G: GPS doi chieu < 30 s · Q: con quay giu (tau cham/dung) · T: dat tay · -: chua co
  if (!headingShown()) return '-';
  if (headingTrusted()) return 'G';
  return hdgRef == 'T' ? 'T' : 'Q';
}
static uint32_t headingAgeS() { return headingShown() ? (millis() - hdgRefMs) / 1000 : 0; }

// ============ BO DIEU KHIEN ============
static void disengage(const char* why) {
  apMode = AP_STBY; wantDir = 0; setAlarm(why);
}
// AUTO cua chinh ESP32 (trang web / lenh AUTO): huong lenh tien dan toi huong dat, PID + toc do quay cua gyro,
// ra GOC LAI MUON CO (rudTarget) - motorTask giu goc lai do
static void controlTask(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 100) return;
  float dt = (now - last) / 1000.0f;
  last = now;
  if (dt > 0.3f) dt = 0.3f;
  if (apMode != AP_AUTO) { cmdHdg = yaw; return; }
  if (!headingTrusted()) { disengage("Mat huong GPS/gyro - STANDBY"); return; }

  float dh = wrap180(targetHdg - cmdHdg), st = TURN_RATE_DPS * dt, rref = 0;
  if (fabsf(dh) > st) { cmdHdg = wrap360(cmdHdg + (dh > 0 ? st : -st)); rref = dh > 0 ? TURN_RATE_DPS : -TURN_RATE_DPS; }
  else cmdHdg = targetHdg;
  float e = wrap180(cmdHdg - yaw);
  if (fabsf(e) < 20.0f && fabsf(rudderCmd) < RUDDER_CMD_MAX) {
    iTerm += KI * e * dt;
    if (iTerm > I_MAX) iTerm = I_MAX;
    if (iTerm < -I_MAX) iTerm = -I_MAX;
  }
  float cmd = KP * e + iTerm + KD * (rref - yawRateF);
  if (cmd > RUDDER_CMD_MAX) cmd = RUDDER_CMD_MAX;
  if (cmd < -RUDDER_CMD_MAX) cmd = -RUDDER_CMD_MAX;
  if (cmd > rudLimit) cmd = rudLimit;
  if (cmd < -rudLimit) cmd = -rudLimit;
  rudderCmd = cmd;
  rudTarget = cmd;

  static uint32_t offSince = 0;               // canh bao lech huong lon
  if (fabsf(e) > 45.0f) {
    if (offSince == 0) offSince = now;
    if (now - offSince > 10000) setAlarm("Lech huong lon > 45 do");
  } else offSince = 0;
}

// ============ LENH ============
// ============ PHAO CAMERA: TRAM THU LoRa SX1262 (v4.5, anh xa v4.6) ============
// Module SX1262 gan them (tuy chon): SCK 14, MISO 35, MOSI 13, NSS 5, BUSY 39, NRESET 4, 3,3 V, GND; anten 920 MHz dat cao.
// E22-900M22S: noi TXEN voi DIO2 tren module, RXEN -> GPIO23 (dat LORA_RXEN = 23). Khong gan module: phan nay tu tat.
// Phao bao vi tri (SF11) -> tram tra loi lenh + xin anh chua co (SF7-10 theo do manh song) -> phao gui tung manh 200 byte
// -> tram bao manh thieu -> du thi ghep anh, giu trong RAM (~80 KB), ung dung tai qua /phao.jpg.
// Ung dung nhan: $PHTPB (phao: vi tri, pin, bao dong...) va $PHTPI (co anh moi).
// v4.6 + phao v1.1 (goi vi tri 27 byte, byte 26 = phien ban | 0x80 neu phao doi goi C o SF12): anh xa (so anh | 0x8000)
// o SF11-12 khi song khong du cho anh ro; goi C o SF12 (neu phao bao), goi K o SF cao hon SF anh 2 bac (toi da 12).
const uint32_t LORA_FREQ = 921400000;        // giong phao
const int8_t   LORA_DBM = 11;                // anten 5 dBi + 2 m cap: ~12 dBm ERP (<= 25 mW ERP)
const uint8_t  SF_BAO = 11;
const uint8_t  SF_LENH = 12;                 // v4.6: goi C cho phao v1.1 (chieu tau -> phao yeu hon: anten loi hon phai giam cong suat)
const int LORA_SCK = 14, LORA_MISO = 35, LORA_MOSI = 13, LORA_NSS = 5, LORA_BUSY = 39, LORA_RST = 4, LORA_RXEN = -1;
const int LBT_DBM = -85;
SPIClass loraSPI(HSPI);
static void cors();
// ============ SX1262 (LoRa) - trinh dieu khien toi gian, khong can thu vien ============
bool loraOk = false, loraTcxo = false;
uint8_t loraSf = 0;
static void sxBusy(uint32_t ms) {
  if (LORA_BUSY < 0) { delayMicroseconds(400); return; }
  uint32_t t = millis();
  while (digitalRead(LORA_BUSY) == HIGH && millis() - t < ms) delayMicroseconds(10);
}
// gui op, a[], d[] roi doc nr byte vao r (lenh doc: a[] ket thuc bang 0x00 de lay byte trang thai)
static void sx(uint8_t op, const uint8_t* a, uint8_t na, const uint8_t* d, uint8_t nd, uint8_t* r, uint8_t nr) {
  sxBusy();
  loraSPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  digitalWrite(LORA_NSS, LOW);
  loraSPI.transfer(op);
  for (uint8_t i = 0; i < na; i++) loraSPI.transfer(a[i]);
  for (uint8_t i = 0; i < nd; i++) loraSPI.transfer(d[i]);
  for (uint8_t i = 0; i < nr; i++) r[i] = loraSPI.transfer(0x00);
  digitalWrite(LORA_NSS, HIGH);
  loraSPI.endTransaction();
}
#define SXC(op, ...) do { const uint8_t _a[] = {__VA_ARGS__}; sx(op, _a, sizeof(_a)); } while (0)
static void sxWReg(uint16_t ad, const uint8_t* d, uint8_t n) { uint8_t a[2] = {(uint8_t)(ad >> 8), (uint8_t)ad}; sx(0x0D, a, 2, d, n); }
static void sxRReg(uint16_t ad, uint8_t* r, uint8_t n) { uint8_t a[3] = {(uint8_t)(ad >> 8), (uint8_t)ad, 0}; sx(0x1D, a, 3, nullptr, 0, r, n); }
static uint16_t sxErr() { uint8_t a[1] = {0}, r[2]; sx(0x17, a, 1, nullptr, 0, r, 2); return (uint16_t)(r[0] << 8 | r[1]); }
static uint16_t sxIrq() { uint8_t a[1] = {0}, r[2]; sx(0x12, a, 1, nullptr, 0, r, 2); return (uint16_t)(r[0] << 8 | r[1]); }
static void sxClr() { SXC(0x02, 0xFF, 0xFF); }
static void sxStby() { SXC(0x80, 0x00); if (LORA_RXEN >= 0) digitalWrite(LORA_RXEN, LOW); }
static void sxMod(uint8_t sf) { sxStby(); SXC(0x8B, sf, 0x04, 0x01, (uint8_t)(sf >= 11 ? 1 : 0)); loraSf = sf; }   // BW125, CR4/5, LDRO SF11-12
static void sxPkt(uint8_t len) { SXC(0x8C, 0x00, 0x0C, 0x00, len, 0x01, 0x00); }                         // preamble 12, header, CRC
static uint32_t loraAirMs(uint8_t sf, uint8_t n) {
  float ts = (float)(1UL << sf) / 125.0f;
  int de = sf >= 11 ? 1 : 0, num = 8 * n - 4 * sf + 28 + 16, den = 4 * (sf - 2 * de);
  int ns = 8 + (num > 0 ? (num + den - 1) / den * 5 : 0);
  return (uint32_t)((16.25f + ns) * ts + 0.999f);
}
static bool sxInit() {
  pinMode(LORA_NSS, OUTPUT); digitalWrite(LORA_NSS, HIGH);
  if (LORA_BUSY >= 0) pinMode(LORA_BUSY, INPUT);
  if (LORA_RXEN >= 0) { pinMode(LORA_RXEN, OUTPUT); digitalWrite(LORA_RXEN, LOW); }
  loraSPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, -1);
  if (LORA_RST >= 0) { pinMode(LORA_RST, OUTPUT); digitalWrite(LORA_RST, LOW); delay(2); digitalWrite(LORA_RST, HIGH); delay(10); }
  SXC(0x80, 0x00);
  const uint8_t sw[2] = {0x44, 0x84};             // sync word rieng cua Hai Trinh (khong lan LoRaWAN, Meshtastic)
  uint8_t rb[2] = {0, 0};
  sxWReg(0x0740, sw, 2); sxRReg(0x0740, rb, 2);
  if (rb[0] != sw[0] || rb[1] != sw[1]) return false;     // khong co module / noi sai day
  SXC(0x8A, 0x01);                                // LoRa
  SXC(0x96, 0x00);                                // nguon LDO (module nao cung chay)
  SXC(0x9D, 0x01);                                // DIO2 dieu khien chuyen mach anten
  SXC(0x07, 0x00, 0x00);
  SXC(0x89, 0x7F); sxBusy(50);                    // hieu chinh: thach anh thuong
  if (sxErr() & 0x003F) {                         // loi: module dung TCXO -> cap 1,8 V qua DIO3 roi hieu chinh lai
    SXC(0x07, 0x00, 0x00);
    SXC(0x97, 0x02, 0x00, 0x01, 0x40); loraTcxo = true;
    SXC(0x89, 0x7F); sxBusy(50);
    if (sxErr() & 0x003F) return false;
  }
  SXC(0x98, 0xE1, 0xE9);                          // hieu chinh anh 902-928 MHz
  uint32_t frf = (uint32_t)((double)LORA_FREQ * 33554432.0 / 32000000.0);
  SXC(0x86, (uint8_t)(frf >> 24), (uint8_t)(frf >> 16), (uint8_t)(frf >> 8), (uint8_t)frf);
  SXC(0x95, 0x02, 0x02, 0x00, 0x01);              // bo khuech dai toi da +14 dBm
  int p = 22 - (14 - constrain((int)LORA_DBM, -3, 14));
  SXC(0x8E, (uint8_t)p, 0x04);
  SXC(0x8F, 0x00, 0x00);
  sxWReg(0x0740, sw, 2);
  const uint8_t g = 0x96; sxWReg(0x08AC, &g, 1);  // thu nhay hon
  uint8_t c = 0; sxRReg(0x08D8, &c, 1); c |= 0x1E; sxWReg(0x08D8, &c, 1);   // errata: chiu anten uot / lech
  SXC(0x08, 0x02, 0x63, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);                // co ngat: TxDone RxDone HeaderErr CrcErr Timeout
  sxMod(SF_BAO);
  return true;
}
static void sxRx(uint32_t ms) {                   // ms = 0: nghe lien tuc
  sxStby(); sxPkt(255); sxClr();
  if (LORA_RXEN >= 0) digitalWrite(LORA_RXEN, HIGH);
  uint32_t t = ms ? ms * 64 : 0xFFFFFF;
  SXC(0x82, (uint8_t)(t >> 16), (uint8_t)(t >> 8), (uint8_t)t);
}
static int sxRssi() { uint8_t a[1] = {0}, r[1]; sx(0x15, a, 1, nullptr, 0, r, 1); return -(int)r[0] / 2; }
static void sxTx(const uint8_t* d, uint8_t n) {
  sxStby();
  const uint8_t a[1] = {0}; sx(0x0E, a, 1, d, n);
  sxPkt(n); sxClr();
  SXC(0x83, 0x00, 0x00, 0x00);
}
static int sxRead(uint8_t* b, int8_t* snr, int16_t* rssi) {
  uint8_t a[1] = {0}, st[2]; sx(0x13, a, 1, nullptr, 0, st, 2);
  uint8_t ra[2] = {st[1], 0}; sx(0x1E, ra, 2, nullptr, 0, b, st[0]);
  uint8_t p[3]; sx(0x14, a, 1, nullptr, 0, p, 3);
  *rssi = -(int16_t)p[0] / 2; *snr = (int8_t)p[1];          // snr: don vi 0,25 dB
  return st[0];
}


struct Phao {
  uint8_t id, seq, sog, cog, fixAge, fl, cnt, pmin; int32_t lat, lon; uint16_t mv, last, drift, lech; int16_t rssi; int8_t snr; uint32_t seen;
  uint8_t cmd, cmdMin, cmdTry, lechSent; uint16_t cmdDrift, cmdLast;     // lenh cho gui, giu den khi bao vi tri xac nhan
  uint16_t want[24]; uint8_t nWant; uint16_t newest;                    // anh chua co, lay anh moi truoc
  uint8_t ver, c12, sfAdj, nTd; uint16_t tDone[16]; uint8_t nextSf, nextTh; // v4.6: phien ban phao, anh xa da co, SF lan toi
  uint32_t budMs;                                                       // v4.6: phao con duoc phat bao nhieu ms trong gio
  int8_t snrH[3]; uint8_t snrN;                                         // v4.6: SNR 3 lan bao vi tri gan nhat (chon SF theo trung binh)
  // v4.7 tram chuyen tiep: via = tram dang lam thay (tram da xac nhan), wantVia = tram tau muon giao; rId/rSnr: tram nao nghe phao
  uint8_t via, wantVia, rId, swCnt, dSf; uint32_t dSeen, rSeen; int8_t rSnr; int16_t rRssi; uint16_t rNew, rAny, rFull, haveMax;
};
Phao ph[8]; uint8_t phN = 0;
// v4.7: tram chuyen tiep (hardware/esp32_chuyentiep): phao tha giua tau va phao xa; tau giao phao cho tram bang mask
struct Relay {
  uint8_t id, seq, fl, sto, sfAdj, snrN; int32_t lat, lon; uint16_t mv, maskIn, mask, skip, skipSent; int8_t snr, snrH[3]; int16_t rssi; uint32_t seen, budMs;
  uint8_t hOrig; uint16_t hNo;                 // bao tram: tau da co anh moi toi so nay (khoi lay lai)
};
Relay rl[2]; uint8_t rlN = 0;
struct PAnh { uint8_t b; uint16_t no; uint32_t t; int32_t lat, lon; uint16_t len; uint8_t* d; uint8_t th; };   // th: anh xa
PAnh pa[16]; uint8_t paN = 0; size_t paBytes = 0;
const size_t PA_RAM = 80000;
enum { L_OFF, L_RX, L_LBT, L_TX, L_XFER };
uint8_t lSt = L_OFF, lAfter = 0, ltx[48], ltxn = 0, lTry = 0;
uint32_t lT = 0, lDl = 0, lPhaoMs = 0, lPhaoT = 0, lAnhT = 0;
// dang nhan anh
uint8_t xB = 0, xRel = 0, xSf = 9, xKSf = 9, xN = 0, xK = 0, xGot[32]; uint16_t xNo = 0, xLastLen = 0; uint8_t* xBuf = nullptr; uint32_t xLast = 0, xT0 = 0; bool xDone = false;
uint32_t loraRx = 0, loraBad = 0;

static Phao* phFind(uint8_t id, bool add) {
  for (uint8_t i = 0; i < phN; i++) if (ph[i].id == id) return &ph[i];
  if (!add || id == 0 || id > 15) return nullptr;
  if (phN >= 8) {                               // day: bo phao lau khong nghe nhat
    uint8_t o = 0; for (uint8_t i = 1; i < phN; i++) if (ph[i].seen < ph[o].seen) o = i;
    ph[o] = ph[--phN];
  }
  Phao* p = &ph[phN++]; memset(p, 0, sizeof(Phao)); p->id = id; return p;
}
static uint16_t g16(const uint8_t* p) { return (uint16_t)(p[0] | p[1] << 8); }
static int32_t g32(const uint8_t* p) { return (int32_t)((uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24); }
static void phWantDel(Phao* p, uint16_t n) { for (uint8_t i = 0; i < p->nWant; i++) if (p->want[i] == n) { p->want[i] = p->want[--p->nWant]; return; } }
static Relay* rlFind(uint8_t id, bool add) {
  for (uint8_t i = 0; i < rlN; i++) if (rl[i].id == id) return &rl[i];
  if (!add || id == 0 || id > 4) return nullptr;
  if (rlN >= 2) { uint8_t o = rl[1].seen < rl[0].seen ? 1 : 0; rl[o] = rl[--rlN]; }
  Relay* r = &rl[rlN++]; memset(r, 0, sizeof(Relay)); r->id = id; r->budMs = 0xFFFFFFFFUL; return r;
}
static uint8_t phServedBy(uint8_t id) {         // tram dang lam thay phao nay (tram xac nhan trong goi R) -> tau khong tra loi phao
  for (uint8_t i = 0; i < rlN; i++) if ((rl[i].maskIn >> id & 1) && millis() - rl[i].seen < 1200000UL) return rl[i].id;   // 20 phut khong nghe tram: tau tu lam lai
  return 0;
}
static void phSentence(const Phao* p) {
  char b[160]; bool rv = p->via || (p->rId && millis() - p->dSeen > 180000UL);   // qua tram: song la song tram nghe phao
  snprintf(b, sizeof b, "PHTPB,%u,%.6f,%.6f,%.1f,%u,%u,%.2f,%u,%u,%u,%u,%u,%d,%.1f,%lu,%u,%u", p->id, p->lat * 1e-6, p->lon * 1e-6, p->sog / 10.0,
           p->cog * 2u, p->fixAge, p->mv / 1000.0, p->fl, p->drift, p->last, p->cnt, p->pmin, rv ? p->rRssi : p->rssi, (rv ? p->rSnr : p->snr) / 4.0,
           (unsigned long)((millis() - p->seen) / 1000), p->lech, rv ? (p->via ? p->via : p->rId) : 0);
  sendSentence(b);
}
static void rlSentence(const Relay* r) {
  char b[120];
  snprintf(b, sizeof b, "PHTPR,%u,%.6f,%.6f,%.2f,%u,%d,%.1f,%lu,%u,%u", r->id, r->lat * 1e-6, r->lon * 1e-6, r->mv / 1000.0, r->fl, r->rssi, r->snr / 4.0,
           (unsigned long)((millis() - r->seen) / 1000), r->maskIn, r->sto);
  sendSentence(b);
}
static void paSentence(const PAnh& a) {
  char b[100];
  snprintf(b, sizeof b, "PHTPI,%u,%u,%lu,%.6f,%.6f,%u,%u", a.b, a.no, (unsigned long)a.t, a.lat * 1e-6, a.lon * 1e-6, a.len, a.th);
  sendSentence(b);
}
static void paAdd(uint8_t b, uint16_t no16, const uint8_t* d, uint16_t len) {   // d = 12 byte dau (gio, vi tri) + JPEG; no16 bit 0x8000 = anh xa
  if (len <= 12) return;
  uint16_t jl = len - 12, no = no16 & 0x7FFF; uint8_t th = (no16 & 0x8000) ? 1 : 0;
  for (uint8_t i = 0; i < paN; i++) if (pa[i].b == b && pa[i].no == no && pa[i].th == th) return;
  uint8_t* m = nullptr;
  while (paN && (paN >= 16 || paBytes + jl > PA_RAM || !(m = (uint8_t*)malloc(jl)))) {   // het cho: bo anh cu nhat
    paBytes -= pa[0].len; free(pa[0].d); memmove(pa, pa + 1, sizeof(PAnh) * (paN - 1)); paN--;
  }
  if (!m && !(m = (uint8_t*)malloc(jl))) return;
  memcpy(m, d + 12, jl);
  PAnh& a = pa[paN++]; a.b = b; a.no = no; a.th = th; a.t = (uint32_t)g32(d); a.lat = g32(d + 4); a.lon = g32(d + 8); a.len = jl; a.d = m; paBytes += jl;
  paSentence(a);
  Serial.printf("# PHAO %u: %s %u (%u byte, SF%u)\r\n", b, th ? "anh xa" : "anh", no, jl, xSf);
}
static uint8_t sfFor(int8_t snrQ, uint8_t maxSf) {   // SNR bao vi tri (SF11) -> SF nhanh nhat con du 4 dB
  float s = snrQ / 4.0f;                        // nguong giai ma SF7..12: -7,5 -10 -12,5 -15 -17,5 -20 dB
  for (uint8_t sf = 7; sf <= maxSf; sf++) if (s > -7.5f - 2.5f * (sf - 7) + 4.0f) return sf;
  return 0;                                     // qua yeu: chi lay vi tri
}
static bool tdHas(const Phao* p, uint16_t n) { for (uint8_t i = 0; i < p->nTd; i++) if (p->tDone[i] == n) return true; return false; }
static void tdAdd(Phao* p, uint16_t n) {
  if (tdHas(p, n)) return;
  if (p->nTd >= 16) { memmove(p->tDone, p->tDone + 1, sizeof(uint16_t) * 15); p->nTd = 15; }
  p->tDone[p->nTd++] = n;
}
static void lListen() { if (loraSf != SF_BAO) sxMod(SF_BAO); sxRx(0); lSt = L_RX; }
static void lSend(uint8_t n, uint8_t after) {   // nghe truoc khi phat (dang o che do thu)
  ltxn = n; lAfter = after; lTry = 0; lSt = L_LBT; lT = millis(); lDl = 2;   // 2 ms: may thu vua bat, RSSI on dinh
}
static void xEnd() {
  Phao* p = phFind(xB, false);                 // v4.6: gui hong thi lan sau cham hon 1 bac SF (toi da 2), xong thi nhanh lai
  Relay* r = xRel ? rlFind(xRel, false) : nullptr;
  if (r) { if (xDone) { if (r->sfAdj) r->sfAdj--; } else if (r->sfAdj < 2) r->sfAdj++; }
  else if (p && p->ver >= 2) { if (xDone) { if (p->sfAdj) p->sfAdj--; } else if (p->sfAdj < 2) p->sfAdj++; }
  if (xBuf) { free(xBuf); xBuf = nullptr; } xRel = 0; lListen();
}
static void xSendK() {                         // K (toi phao) hoac L (toi tram chuyen tiep, them so phao goc): manh con thieu
  uint8_t o = xRel ? 1 : 0;
  uint8_t* k = ltx; k[0] = 'H'; k[1] = xRel ? 'L' : 'K'; k[2] = xRel ? xRel : xB; if (xRel) k[3] = xB; k[3 + o] = (uint8_t)xNo; k[4 + o] = (uint8_t)(xNo >> 8);
  uint8_t nb = (uint8_t)((xN + 7) / 8); bool all = xN > 0;
  for (uint8_t i = 0; i < nb; i++) { uint8_t m = 0; for (uint8_t j = 0; j < 8 && i * 8 + j < xN; j++) if (!(xGot[i] >> j & 1)) m |= (uint8_t)(1 << j); k[7 + o + i] = m; if (m) all = false; }
  k[5 + o] = all ? 1 : 0; k[6 + o] = all ? 0 : nb;
  if (loraSf != xKSf) { sxMod(xKSf); sxRx(0); }  // v4.6: goi K o SF cao hon (phao nghe o do)
  lSend(all ? (uint8_t)(7 + o) : (uint8_t)(7 + o + nb), 2);
  xK++;
}
// cap nhat phao tu goi vi tri (nghe truc tiep, hoac tram chuyen tiep dung lai goi do: ageMs = tram nghe cach day bao lau)
static Phao* phApply(const uint8_t* b, int n, int8_t snr, int16_t rssi, bool direct, uint32_t ageMs) {
  Phao* p = phFind(b[2], true); if (!p) return nullptr;
  uint32_t now = millis();
  if (!direct && now - p->dSeen < 90000UL && p->seen && (int32_t)(now - ageMs - p->seen) <= 0) return p;   // da co tin moi hon (nghe truc tiep)
  p->seq = b[3]; p->lat = g32(b + 4); p->lon = g32(b + 8); p->sog = b[12]; p->cog = b[13]; p->fixAge = b[14]; p->mv = g16(b + 15);
  p->fl = b[17]; p->last = g16(b + 18); p->cnt = b[20]; p->drift = g16(b + 21); p->pmin = b[23]; p->lech = n >= 26 ? g16(b + 24) : 0;
  if (direct) { p->snr = snr; p->rssi = rssi; }
  p->seen = now - ageMs;
  p->ver = n >= 27 ? (b[26] & 0x0F) : 1; p->c12 = n >= 27 && (b[26] & 0x80); if (direct) p->budMs = n >= 28 ? b[27] * 4000UL : 0xFFFFFFFFUL;
  // lenh da xong chua
  if ((p->cmd & 1) && (p->last != p->cmdLast || p->cmdTry >= 4)) p->cmd &= ~1;
  if ((p->cmd & 2) && (((p->fl & 16) && p->drift < 30) || p->cmdTry >= 4)) p->cmd &= ~2;
  if ((p->cmd & 4) && (!(p->fl & 1) || p->cmdTry >= 4)) p->cmd &= ~4;
  if ((p->cmd & 8) && (p->pmin == p->cmdMin || p->cmdTry >= 4)) p->cmd &= ~8;
  if ((p->cmd & 16) && (p->lech == p->cmdDrift || p->lechSent >= 4)) p->cmd &= ~16;
  if (!p->cmd) p->cmdTry = 0;
  // anh chua co: tu so cu nhat phao con giu den moi nhat
  uint16_t oldest = p->cnt ? (uint16_t)(p->last - p->cnt + 1) : (uint16_t)(p->last + 1);
  for (uint8_t i = 0; i < p->nWant;) if (p->want[i] < oldest || p->want[i] > p->last) p->want[i] = p->want[--p->nWant]; else i++;
  for (uint32_t k = max((uint32_t)p->newest + 1, (uint32_t)oldest); k <= p->last; k++) {
    bool have = false; for (uint8_t i = 0; i < paN; i++) if (pa[i].b == p->id && pa[i].no == k) have = true;
    if (have) continue;
    if (p->nWant >= 24) { uint8_t o = 0; for (uint8_t i = 1; i < p->nWant; i++) if (p->want[i] < p->want[o]) o = i; p->want[o] = p->want[--p->nWant]; }
    p->want[p->nWant++] = (uint16_t)k;
  }
  if (p->last > p->newest) p->newest = p->last;
  return p;
}
// phao nghe ro truc tiep thi tau tu lam; khong nghe (hoac qua yeu) ma tram chuyen tiep nghe duoc thi giao cho tram.
// Doi qua lai can 2-3 lan lien de khoi lung tung; tau chi tra loi phao khi khong tram nao dang lam thay (khong dung do).
static void phAssign(Phao* p) {
  uint32_t now = millis();
  bool dOk = p->dSeen && now - p->dSeen < 180000UL && p->dSf && p->dSf <= 11;
  bool rOk = p->rId && now - p->rSeen < 900000UL && rlFind(p->rId, false);
  if (!p->wantVia) { if (!dOk && rOk) { if (++p->swCnt >= 2) { p->wantVia = p->rId; p->swCnt = 0; } } else p->swCnt = 0; }
  else if (!rOk && dOk) { p->wantVia = 0; p->swCnt = 0; }
  else { if (dOk && p->dSf <= 10) { if (++p->swCnt >= 3) { p->wantVia = 0; p->swCnt = 0; } } else p->swCnt = 0; }
  for (uint8_t i = 0; i < rlN; i++) {
    Relay& r = rl[i]; uint16_t bit = (uint16_t)(1 << p->id);
    if (p->wantVia == r.id) { if (!(r.mask & bit)) { r.mask |= bit; r.hOrig = p->id; r.hNo = p->haveMax; } } else r.mask &= (uint16_t)~bit;
    if (dOk && !p->wantVia) r.skip |= bit; else r.skip &= (uint16_t)~bit;
  }
  p->via = phServedBy(p->id);
}
static void onBeacon(const uint8_t* b, int n, int8_t snr, int16_t rssi) {
  Phao* p = phApply(b, n, snr, rssi, true, 0); if (!p) return;
  p->dSeen = millis();
  bool v2 = p->ver >= 2;
  // song bien lam SNR len xuong vai dB moi goi: lay trung binh 3 lan bao vi tri gan nhat, du 3 dB (tram gui lai manh mat)
  p->snrH[p->snrN % 3] = snr; if (p->snrN < 250) p->snrN++;
  int se = 0; uint8_t k = p->snrN < 3 ? p->snrN : 3; for (uint8_t i = 0; i < k; i++) se += p->snrH[i];
  se = se / k + 4;                              // +1 dB (don vi 0,25 dB): sfFor de du 4 dB -> con du 3 dB
  uint8_t sf = sfFor(v2 ? (int8_t)constrain(se, -127, 127) : snr, v2 ? 12 : 10);
  p->dSf = sfFor((int8_t)constrain(se, -127, 127), 12);
  phAssign(p);
  phSentence(p);
  if (p->via) { p->nextSf = 0; return; }        // tram chuyen tiep dang lam thay: tau khong tra loi (tranh dung do)
  if (sf && v2 && p->sfAdj) sf = (uint8_t)min(12, sf + p->sfAdj);
  uint16_t want = 0, wantTh = 0;
  if (!(p->cmd & 1) && sf && !(p->mv && p->mv < 3350)) for (uint8_t i = 0; i < p->nWant; i++) {
    if (p->want[i] > want) want = p->want[i];
    if (v2 && !tdHas(p, p->want[i]) && p->want[i] > wantTh) wantTh = p->want[i];
  }
  // phao bao con duoc phat bao lau trong gio: anh ro ~41 manh, anh xa ~8 manh (+20 % cho goi gui lai)
  bool fullFits = !sf || p->budMs >= 49UL * loraAirMs(sf, 207), thFits = !sf || p->budMs >= 10UL * loraAirMs(sf, 207);
  bool useTh = v2 && wantTh && thFits && (sf >= 11 || !fullFits || (sf == 10 && wantTh >= want));
  if (useTh) want = (uint16_t)(wantTh | 0x8000);   // anh xa
  else if (v2 && (sf >= 11 || !fullFits)) want = 0;   // qua xa cho anh ro / het gio phat, anh xa da co het
  p->nextSf = sf; p->nextTh = (want & 0x8000) ? 1 : 0;
  if (!p->cmd && !want) return;
  uint8_t* c = ltx; c[0] = 'H'; c[1] = 'C'; c[2] = p->id; c[3] = p->seq; c[4] = (uint8_t)(p->cmd | (want && p->nWant > 1 ? 32 : 0)); c[5] = p->cmdMin; c[6] = (uint8_t)p->cmdDrift; c[7] = (uint8_t)(p->cmdDrift >> 8);
  c[8] = (uint8_t)want; c[9] = (uint8_t)(want >> 8); c[10] = sf ? sf : 9; c[11] = 2;   // byte 11: tram v4.6
  if (p->cmd) { p->cmdTry++; if (p->cmd & 16) p->lechSent++; }
  if (want) { xB = p->id; xNo = want; xSf = sf; xKSf = v2 ? (uint8_t)min(12, sf + 2) : sf; }
  uint8_t cs = p->c12 ? SF_LENH : SF_BAO;
  if (loraSf != cs) { sxMod(cs); sxRx(0); }     // nghe kenh (LBT) o che do thu
  lSend(12, want ? 1 : 0);
}
static void onData(const uint8_t* b, int n, bool rel) {   // D (tu phao) hoac E (tu tram chuyen tiep: them so tram, so phao goc)
  uint8_t o = rel ? 1 : 0;
  if (n < 7 + o || (rel ? (b[2] != xRel || b[3] != xB) : b[2] != xB) || g16(b + 3 + o) != xNo) return;
  xLast = millis();
  uint8_t idx = b[5 + o], tot = b[6 + o];
  Phao* p = phFind(xB, false);
  if (tot == 0) {                               // phao khong con anh nay (anh xa: chi bo anh xa, van doi anh ro)
    if (rel) { if (p) { int k = (int)p->rNew - (int)(xNo & 0x7FFF); if (k >= 0 && k < 16) { if (xNo & 0x8000) tdAdd(p, xNo & 0x7FFF); else p->rFull &= (uint16_t)~(1 << k); } } }   // tram khong co: doi goi R sau
    else if (p) { if (xNo & 0x8000) tdAdd(p, xNo & 0x7FFF); else phWantDel(p, xNo); }
    xDone = true; xEnd(); return;
  }
  if (xDone) { xSendK(); return; }              // phao chua nghe bao du: bao lai
  if (!xBuf) {
    if (tot > 160) { xEnd(); return; }
    xN = tot; memset(xGot, 0, sizeof xGot); xLastLen = 0;
    xBuf = (uint8_t*)malloc((size_t)xN * 200);
    if (!xBuf) { xEnd(); return; }
  }
  if (tot != xN || idx >= xN) return;
  int dl = n - 7 - o; if (dl > 200) dl = 200;
  memcpy(xBuf + (size_t)idx * 200, b + 7 + o, (size_t)dl);
  xGot[idx / 8] |= (uint8_t)(1 << (idx % 8));
  if (idx == xN - 1) xLastLen = (uint16_t)dl;
  bool all = true; for (uint8_t i = 0; i < xN; i++) if (!(xGot[i / 8] >> (i % 8) & 1)) all = false;
  if (all) {
    uint32_t len = (uint32_t)(xN - 1) * 200 + xLastLen;
    paAdd(xB, xNo, xBuf, (uint16_t)len);
    if (p) { if (xNo & 0x8000) tdAdd(p, xNo & 0x7FFF); else { phWantDel(p, xNo); tdAdd(p, xNo); if (xNo > p->haveMax) p->haveMax = xNo; } }
    free(xBuf); xBuf = nullptr; xDone = true; xSendK();
  } else if (idx == xN - 1) xSendK();          // het luot ma con thieu
}
static bool phWantHas(const Phao* p, uint16_t n) { for (uint8_t i = 0; i < p->nWant; i++) if (p->want[i] == n) return true; return false; }
// goi R cua tram chuyen tiep: vi tri, pin tram + vi tri, pin, anh tram dang giu cua tung phao xa -> tra loi Q neu can
static void rlReply(Relay* r) {
  uint32_t now = millis();
  Phao* pc = nullptr;
  for (uint8_t i = 0; i < phN && !pc; i++) if (ph[i].cmd && (ph[i].via == r->id || ph[i].wantVia == r->id)) pc = &ph[i];
  int se = 0; uint8_t k = r->snrN < 3 ? r->snrN : 3; for (uint8_t i = 0; i < k; i++) se += r->snrH[i];
  se = k ? se / k + 4 : r->snr;
  uint8_t sf = sfFor((int8_t)constrain(se, -127, 127), 12);
  if (sf && r->sfAdj) sf = (uint8_t)min(12, sf + r->sfAdj);
  uint8_t wo = 0; uint16_t wn = 0;
  bool fullFits = sf && r->budMs >= 49UL * loraAirMs(sf, 208), thFits = sf && r->budMs >= 10UL * loraAirMs(sf, 208);
  for (uint8_t i = 0; i < phN && !wo && thFits; i++) {
    Phao& q = ph[i];
    if (q.rId != r->id || !q.rNew || now - q.rSeen > 900000UL) continue;
    for (uint8_t b = 0; b < 16 && !wo; b++) {
      if (!(q.rAny >> b & 1) || q.rNew < b + 1) continue;
      uint16_t no = (uint16_t)(q.rNew - b);
      if (!phWantHas(&q, no)) continue;          // tau da co anh ro
      if ((q.rFull >> b & 1) && sf <= 10 && fullFits) { wo = q.id; wn = no; }
      else if (!tdHas(&q, no)) { wo = q.id; wn = (uint16_t)(no | 0x8000); }
    }
  }
  if (!(r->mask != r->maskIn || r->skip != r->skipSent || pc || wo || r->hOrig)) return;
  uint8_t* q = ltx; q[0] = 'H'; q[1] = 'Q'; q[2] = r->id; q[3] = r->seq;
  q[4] = (uint8_t)r->mask; q[5] = (uint8_t)(r->mask >> 8); q[6] = (uint8_t)r->skip; q[7] = (uint8_t)(r->skip >> 8);
  q[8] = pc ? pc->id : 0; q[9] = pc ? pc->cmd : 0; q[10] = pc ? pc->cmdMin : 0; q[11] = pc ? (uint8_t)pc->cmdDrift : 0; q[12] = pc ? (uint8_t)(pc->cmdDrift >> 8) : 0;
  q[13] = wo; q[14] = (uint8_t)wn; q[15] = (uint8_t)(wn >> 8); q[16] = sf ? sf : 12; q[17] = r->hOrig; q[18] = (uint8_t)r->hNo; q[19] = (uint8_t)(r->hNo >> 8);
  r->skipSent = r->skip; r->hOrig = 0;
  if (pc) { pc->cmdTry++; if (pc->cmd & 16) pc->lechSent++; }
  if (wo) { xRel = r->id; xB = wo; xNo = wn; xSf = sf; xKSf = (uint8_t)min(12, sf + 2); }
  if (loraSf != SF_LENH) { sxMod(SF_LENH); sxRx(0); }
  lSend(20, wo ? 1 : 0);
}
static void onRelay(const uint8_t* b, int n, int8_t snr, int16_t rssi) {
  if (n < 20) return;
  Relay* r = rlFind(b[2], true); if (!r) return;
  uint32_t now = millis();
  r->seq = b[3]; r->lat = g32(b + 4); r->lon = g32(b + 8); r->mv = g16(b + 12); r->fl = b[14]; r->budMs = b[15] * 4000UL; r->maskIn = g16(b + 16); r->sto = b[19];
  r->snr = snr; r->rssi = rssi; r->seen = now;
  r->snrH[r->snrN % 3] = snr; if (r->snrN < 250) r->snrN++;
  for (uint8_t i = 0; i < b[18] && 20 + 34 * (i + 1) <= n; i++) {
    const uint8_t* e = b + 20 + 34 * i;
    uint8_t bb[28] = {'H', 'B', e[0], e[1], e[2], e[3], e[4], e[5], e[6], e[7], e[8], e[9], e[10], e[11], e[12], e[13], e[14], e[15], e[18], e[19], e[20], e[16], e[17], e[21], e[22], e[23], e[27], 0};
    uint32_t age = e[26] * 4000UL;
    Phao* p = phApply(bb, 28, 0, 0, false, age); if (!p) continue;
    p->rId = r->id; p->rSeen = now - age; p->rSnr = (int8_t)e[24]; p->rRssi = -(int16_t)e[25];
    p->rNew = g16(e + 28); p->rAny = g16(e + 30); p->rFull = g16(e + 32);
    phAssign(p); phSentence(p);
  }
  for (uint8_t i = 0; i < phN; i++) ph[i].via = phServedBy(ph[i].id);
  rlSentence(r);
  rlReply(r);
}
static void loraTask(uint32_t now) {
  if (lSt == L_OFF) return;
  if (lSt == L_LBT) {
    if (now - lT < lDl) return;
    if (sxRssi() > LBT_DBM && ++lTry < 8) { lT = now; lDl = 30 + (uint32_t)random(60); return; }
    sxTx(ltx, ltxn); lSt = L_TX; lT = now; lDl = loraAirMs(loraSf, ltxn) + 300;
    return;
  }
  if (lSt == L_TX) {
    if (!(sxIrq() & 0x0001) && now - lT < lDl) return;
    sxClr();
    if (lAfter == 1) { sxMod(xSf); sxRx(0); lSt = L_XFER; xT0 = xLast = now; xN = 0; xK = 0; xDone = false; memset(xGot, 0, sizeof xGot); return; }
    if (lAfter == 2) { if (loraSf != xSf) sxMod(xSf); sxRx(0); lSt = L_XFER; xLast = now; return; }
    lListen(); return;
  }
  uint16_t irq = sxIrq();
  if (irq & 0x0002) {
    uint8_t b[256]; int8_t snr; int16_t rssi;
    int n = sxRead(b, &snr, &rssi); sxClr();
    if (irq & 0x0060) { loraBad++; return; }
    loraRx++;
    if (n >= 3 && b[0] == 'H') {
      if (lSt == L_RX && b[1] == 'B' && n >= 24) onBeacon(b, n, snr, rssi);
      else if (lSt == L_RX && b[1] == 'R' && n >= 20) onRelay(b, n, snr, rssi);    // v4.7: tram chuyen tiep
      else if (lSt == L_XFER && b[1] == 'D' && !xRel) onData(b, n, false);
      else if (lSt == L_XFER && b[1] == 'E' && xRel) onData(b, n, true);
    }
    return;
  }
  if (irq & 0x0060) { sxClr(); loraBad++; }
  if (lSt == L_XFER) {                          // het thoi gian cho
    uint32_t chunk = loraAirMs(xSf, 207), gap = chunk * 5 / 2 + 200;
    if (xDone) { if (now - xLast > 3 * chunk + 1500) xEnd(); return; }
    if (!xN) { if (now - xT0 > 2 * chunk + 3000) xEnd(); return; }       // phao khong gui
    if (now - xLast > gap) { if (xK >= 8) xEnd(); else xSendK(); }
  }
}
static void loraPeriodic(uint32_t now) {
  if (lSt == L_OFF) return;
  if (now - lPhaoT >= 10000) {
    lPhaoT = now; for (uint8_t i = 0; i < phN; i++) if (now - ph[i].seen < 3600000UL) phSentence(&ph[i]);
    for (uint8_t i = 0; i < rlN; i++) if (now - rl[i].seen < 3600000UL) rlSentence(&rl[i]);
  }
  if (now - lAnhT >= 30000) {                   // nhac anh moi nhat tung phao (ung dung moi noi vao)
    lAnhT = now;
    for (uint8_t i = 0; i < phN; i++) { int k = -1; for (uint8_t j = 0; j < paN; j++) if (pa[j].b == ph[i].id && (k < 0 || pa[j].no > pa[k].no)) k = j; if (k >= 0) paSentence(pa[k]); }
  }
}
static void loraBegin() {
  if (sxInit()) { lListen(); Serial.printf("# LoRa: SX1262 %s, %.1f MHz, %d dBm - tram thu phao camera\r\n", loraTcxo ? "TCXO" : "thach anh", LORA_FREQ / 1e6, LORA_DBM); }
  else lSt = L_OFF;
}
static const char* phaoCmd(const char* arg) {   // PHAO · PHAO,<so>,CHUP|NEO|TAT|ANH,<phut>|LECH,<m>
  static char r[600];
  if (lSt == L_OFF) return "LOI khong thay module LoRa SX1262 (xem chan noi trong chuong trinh)";
  if (!arg || !*arg) {
    int w = snprintf(r, sizeof r, "OK PHAO %u phao, %u anh (%u KB)", phN, paN, (unsigned)(paBytes / 1024));
    for (uint8_t i = 0; i < rlN && w < (int)sizeof r - 80; i++)
      w += snprintf(r + w, sizeof r - w, " | tram chuyen tiep %u: %lus truoc, pin %.2fV, SNR %.1f, giu %u anh, lam thay phao 0x%04X", rl[i].id,
                    (unsigned long)((millis() - rl[i].seen) / 1000), rl[i].mv / 1000.0, rl[i].snr / 4.0, rl[i].sto, rl[i].maskIn);
    for (uint8_t i = 0; i < phN && w < (int)sizeof r - 60; i++) {
      Phao& p = ph[i];
      w += snprintf(r + w, sizeof r - w, " | %u (v1.%u): %lus truoc, pin %.2fV, SNR %.1f, anh %u%s%s%s", p.id, p.ver >= 2 ? 1 : 0, (unsigned long)((millis() - p.seen) / 1000), p.mv / 1000.0,
                    p.snr / 4.0, p.last, p.fl & 1 ? ", BAO DONG" : "", p.nWant ? (p.nextSf >= 11 ? ", gui anh xa" : ", dang cho anh") : "", p.via ? ", qua tram chuyen tiep" : "");
    }
    return r;
  }
  int id = atoi(arg); const char* c = strchr(arg, ',');
  Phao* p = phFind((uint8_t)id, false);
  if (!p || !c) return "LOI PHAO,<so phao>,CHUP|NEO|TAT|ANH,<phut>|LECH,<m> (phao phai bao vi tri it nhat mot lan)";
  c++;
  const char* v = strchr(c, ','); int n = v ? atoi(v + 1) : -1;
  if (!strncasecmp(c, "CHUP", 4)) { p->cmd |= 1; p->cmdLast = p->last; }
  else if (!strncasecmp(c, "NEO", 3)) p->cmd |= 2;
  else if (!strncasecmp(c, "TAT", 3)) p->cmd |= 4;
  else if (!strncasecmp(c, "ANH", 3) && n >= 0 && n <= 240) { p->cmd |= 8; p->cmdMin = (uint8_t)n; }
  else if (!strncasecmp(c, "LECH", 4) && n >= 30 && n <= 5000) { p->cmd |= 16; p->cmdDrift = (uint16_t)n; p->lechSent = 0; }
  else return "LOI PHAO,<so phao>,CHUP|NEO|TAT|ANH,<phut>|LECH,<m>";
  p->cmdTry = 0;
  if (p->via || p->wantVia) snprintf(r, sizeof r, "OK PHAO %d: lenh se gui qua tram chuyen tiep %u (tram bao 2 phut/lan, roi toi phao o lan phao bao vi tri sau)", id, p->via ? p->via : p->wantVia);
  else snprintf(r, sizeof r, "OK PHAO %d: lenh se gui khi phao bao vi tri lan toi (toi da ~1 phut)", id);
  return r;
}
static void webPhao() {
  static char b[6000];
  uint32_t now = millis();
  int w = snprintf(b, sizeof b, "{\"lora\":%d,\"rx\":%lu,\"bad\":%lu,\"buoys\":[", lSt != L_OFF, (unsigned long)loraRx, (unsigned long)loraBad);
  for (uint8_t i = 0; i < phN && w < (int)sizeof b - 1600; i++) {
    Phao& p = ph[i];
    w += snprintf(b + w, sizeof b - w, "%s{\"id\":%u,\"lat\":%.6f,\"lon\":%.6f,\"sog\":%.1f,\"cog\":%u,\"fix\":%u,\"mv\":%u,\"fl\":%u,\"drift\":%u,\"last\":%u,\"cnt\":%u,\"min\":%u,\"lech\":%u,\"rssi\":%d,\"snr\":%.1f,\"age\":%lu,\"want\":%u,\"cmd\":%u,\"ver\":%u,\"sf\":%u,\"th\":%u,\"adj\":%u,\"via\":%u,\"rid\":%u,\"rsnr\":%.1f}",
                  i ? "," : "", p.id, p.lat * 1e-6, p.lon * 1e-6, p.sog / 10.0, p.cog * 2u, p.fixAge, p.mv, p.fl, p.drift, p.last, p.cnt, p.pmin, p.lech, p.rssi, p.snr / 4.0,
                  (unsigned long)((now - p.seen) / 1000), p.nWant, p.cmd, p.ver, p.nextSf, p.nextTh, p.sfAdj, p.via, p.rId, p.rSnr / 4.0);
  }
  w += snprintf(b + w, sizeof b - w, "],\"relays\":[");
  for (uint8_t i = 0; i < rlN; i++) {
    Relay& r = rl[i];
    w += snprintf(b + w, sizeof b - w, "%s{\"id\":%u,\"lat\":%.6f,\"lon\":%.6f,\"mv\":%u,\"fl\":%u,\"rssi\":%d,\"snr\":%.1f,\"age\":%lu,\"mask\":%u,\"want\":%u,\"sto\":%u}",
                  i ? "," : "", r.id, r.lat * 1e-6, r.lon * 1e-6, r.mv, r.fl, r.rssi, r.snr / 4.0, (unsigned long)((now - r.seen) / 1000), r.maskIn, r.mask, r.sto);
  }
  w += snprintf(b + w, sizeof b - w, "],\"photos\":[");
  for (uint8_t i = 0; i < paN && w < (int)sizeof b - 120; i++)
    w += snprintf(b + w, sizeof b - w, "%s{\"b\":%u,\"n\":%u,\"t\":%lu,\"lat\":%.6f,\"lon\":%.6f,\"len\":%u,\"th\":%u}", i ? "," : "", pa[i].b, pa[i].no, (unsigned long)pa[i].t,
                  pa[i].lat * 1e-6, pa[i].lon * 1e-6, pa[i].len, pa[i].th);
  snprintf(b + w, sizeof b - w, "]}");
  cors();
  web.send(200, "application/json", b);
}
static void webPhaoJpg() {
  int bId = atoi(web.arg("b").c_str()), no = atoi(web.arg("n").c_str()), th = atoi(web.arg("t").c_str()) ? 1 : 0;   // t=1: anh xa (v4.6)
  cors();
  for (uint8_t i = 0; i < paN; i++) if (pa[i].b == bId && pa[i].no == no && pa[i].th == th) { web.send_P(200, "image/jpeg", (const char*)pa[i].d, pa[i].len); return; }
  web.send(404, "text/plain", "khong co anh");
}

static const char* handleCommand(const char* in) {
  char c[24];
  while (*in == ' ') in++;
  if (!strncasecmp(in, "AISTX,", 6) || !strncasecmp(in, "AISTX ", 6)) {   // v4.4: gui nguyen mot cau NMEA xuong may AIS (D17)
    static char ab[100]; const char* b = in + 6; if (*b == '$' || *b == '!') b++;
    size_t n = strcspn(b, "*\r\n"); if (n == 0 || n > 80) return "LOI AISTX,<cau NMEA> (khong qua 80 ky tu)";
    uint8_t x = 0; for (size_t i = 0; i < n; i++) x ^= (uint8_t)b[i];
    int w = snprintf(ab, sizeof ab, "$%.*s*%02X\r\n", (int)n, b, x);
    AISSerial.write((const uint8_t*)ab, (size_t)w);
    ab[w - 2] = 0; static char rb2[120]; snprintf(rb2, sizeof rb2, "OK AISTX da gui %s", ab); return rb2;
  }
  strncpy(c, in, sizeof(c) - 1); c[sizeof(c) - 1] = 0;
  for (char* p = c; *p; p++) { if (*p == '\r' || *p == '\n') *p = 0; else if (*p >= 'a' && *p <= 'z') *p -= 32; }
  if (c[0] == '+') { c[0] = 'S'; }            // +1 -> S1
  else if (c[0] == '-') { c[0] = 'P'; }       // -10 -> P10
  char* arg = NULL;                           // tham so: "LEFT,400" hoac "LEFT 400"
  for (char* p = c; *p; p++) if (*p == ',' || *p == ' ') { *p = 0; arg = p + 1; break; }

  if (!strcmp(c, "ARM") || !strcmp(c, "ON"))     { armed = true; alarmMsg[0] = 0; lockUntil = 0; return "OK da MO dong co"; }
  if (!strcmp(c, "DISARM") || !strcmp(c, "OFF")) { armed = false; apMode = AP_STBY; rudMode = false; motorStopNow(); return "OK da TAT dong co"; }
  if (!strcmp(c, "STOP"))   { apMode = AP_STBY; rudMode = false; motorStopNow(); return "OK DUNG motor"; }
  static char rb[48];
  if (!strcmp(c, "RUD")) {                    // giu goc lai theo ung dung (5 lan/giay)
    if (!arg || !*arg) return "LOI thieu goc lai (RUD,do)";
    if (!armed) return "LOI dong co dang TAT (gui ON)";
    if (millis() < lockUntil) return "LOI motor dang nghi (chay qua lau)";
    float v = (float)atof(arg);
    if (v > rudLimit) v = rudLimit;
    if (v < -rudLimit) v = -rudLimit;
    if (!rudMode) { wantDir = 0; alarmMsg[0] = 0; }
    rudTarget = v; rudMode = true; rudCmdMs = millis(); apMode = AP_STBY; jogDir = 0;
    char md = motorDir > 0 ? 'R' : motorDir < 0 ? 'L' : 'S';
    if (imuOk) snprintf(rb, sizeof(rb), "OK RUD %.1f %c %.2f", rudderEst, md, yawRateF);
    else snprintf(rb, sizeof(rb), "OK RUD %.1f %c", rudderEst, md);
    return rb;
  }
  if (!strcmp(c, "RSPD") || !strcmp(c, "RLIM") || !strcmp(c, "RLAG")) {   // thong so banh lai, luu vao bo nho
    if (!arg || !*arg) {
      snprintf(rb, sizeof(rb), "OK RSPD %.1f %.1f RLIM %.0f RLAG %u", rudRate, rudRateL, rudLimit, (unsigned)motorLagMs);
      return rb;
    }
    float v = (float)atof(arg);
    if (c[1] == 'S') {
      const char* sep = strpbrk(arg, ", ");              // v4.2: "RSPD,phai,trai"; mot so = ca hai chieu
      float vl = sep ? (float)atof(sep + 1) : v;
      if (v < 0.5f || v > 40.0f || vl < 0.5f || vl > 40.0f) return "LOI RSPD 0.5..40 do/giay";
      if (fabsf(v - rudRate) > 0.05f) { rudRate = v; prefs.putFloat("rspd", v); }
      if (fabsf(vl - rudRateL) > 0.05f) { rudRateL = vl; prefs.putFloat("rspdL", vl); }
      snprintf(rb, sizeof(rb), "OK RSPD %.1f %.1f", rudRate, rudRateL);
    } else if (c[2] == 'I') {
      if (v < 5.0f || v > 45.0f) return "LOI RLIM 5..45 do";
      if (fabsf(v - rudLimit) > 0.05f) { rudLimit = v; prefs.putFloat("rlim", v); }
      snprintf(rb, sizeof(rb), "OK RLIM %.0f", rudLimit);
    } else {
      if (v < 0 || v > 200) return "LOI RLAG 0..200 ms";
      if ((uint16_t)v != motorLagMs) { motorLagMs = (uint16_t)v; prefs.putUShort("rlag", motorLagMs); }
      snprintf(rb, sizeof(rb), "OK RLAG %u", (unsigned)motorLagMs);
    }
    return rb;
  }
  if (!strcmp(c, "PHAO")) return phaoCmd(arg);   // v4.5: phao camera
  if (!strcmp(c, "AIS")) {                     // v4.4: AIS = xem · AIS,4800 dat co dinh · AIS,AUTO tu do
    static char ab[200];
    if (arg && *arg) {
      if (!strcmp(arg, "AUTO")) { aisAuto = true; aisLock = false; aisLines = 0; aisT0 = millis(); prefs.putInt("aisf", 0); return "OK AIS tu do toc do cong"; }
      uint32_t b = (uint32_t)atol(arg); bool ok = false;
      for (uint32_t v : AIS_BAUDS) if (v == b) ok = true;
      if (!ok) return "LOI AIS,4800|9600|19200|38400|57600|115200|AUTO";
      aisAuto = false; aisLock = true; aisBaud = b; AISSerial.updateBaudRate(b); ais.len = 0; aisLines = 0; aisSaved = b;
      prefs.putInt("aisb", (int32_t)b); prefs.putInt("aisf", 1);
      snprintf(ab, sizeof ab, "OK AIS co dinh %lu baud", (unsigned long)b); return ab;
    }
    int w = snprintf(ab, sizeof ab, "OK AIS "); aisText(ab + w, sizeof ab - w); return ab;
  }
  if (!strcmp(c, "GNSS")) {                    // v4.3.1: GNSS = xem · GNSS,0 tat · GNSS,1 tu dong · GNSS,BD uu tien BeiDou · GNSS,GLO uu tien GLONASS
    static char gb[340];
    if (arg && *arg) {
      int m = !strcmp(arg, "BD") || !strcmp(arg, "BDS") || !strcmp(arg, "BEIDOU") ? 2 : !strncmp(arg, "GL", 2) ? 3 : atoi(arg);
      if (m < 0 || m > 3) return "LOI GNSS,0 | GNSS,1 | GNSS,BD | GNSS,GLO";
      if (m != gnssMode) { gnssMode = (uint8_t)m; prefs.putUShort("gnss", gnssMode); }
      if (m && gpsSt == G_RUN && gpsBaud == GPS_FAST_BAUD && gpsRateHz > 1) {
        memset(gnssView, 0, sizeof gnssView); gpsSendGnss();
        snprintf(gb, sizeof gb, "OK GNSS %s - da gui lenh cho GPS, 25 giay sau go GNSS de xem", GNSS_MODE[m]); return gb;
      }
      snprintf(gb, sizeof gb, "OK GNSS %s (ap dung lan bat nguon sau)", GNSS_MODE[m]); return gb;
    }
    char t[110]; gnssText(t, sizeof t, true); int w = snprintf(gb, sizeof gb, "OK GNSS %s | %s | ", GNSS_MODE[gnssMode], t);
    if (w < (int)sizeof gb) gnssAckText(gb + w, sizeof gb - w);
    return gb;
  }
  if (!strcmp(c, "RCAL")) {                   // bien tro goc lai: RCAL,P[,do] het trai · RCAL,C giua · RCAL,S[,do] het phai
    if (!USE_RUDDER_POT) return "LOI chua bat USE_RUDDER_POT";
    if (!arg || !*arg) { snprintf(rb, sizeof(rb), "OK pot %d P%d C%d S%d", analogRead(RUDDER_POT_PIN), potPort, potMid, potStbd); return rb; }
    int raw = analogRead(RUDDER_POT_PIN);
    const char* dg = strchr(arg, ','); float deg = dg ? (float)atof(dg + 1) : 35.0f;
    if (deg < 5 || deg > 60) deg = 35.0f;
    if (arg[0] == 'P') { potPort = raw; potPortDeg = deg; prefs.putInt("pP", raw); prefs.putFloat("pPd", deg); }
    else if (arg[0] == 'C') { potMid = raw; prefs.putInt("pC", raw); rudderEst = 0; }
    else if (arg[0] == 'S') { potStbd = raw; potStbdDeg = deg; prefs.putInt("pS", raw); prefs.putFloat("pSd", deg); }
    else return "LOI RCAL,P / RCAL,C / RCAL,S";
    snprintf(rb, sizeof(rb), "OK RCAL %c = %d%s", arg[0], raw, potCal() ? " (da du 3 diem)" : "");
    return rb;
  }
  if (!strcmp(c, "LEFT") || !strcmp(c, "RIGHT")) {
    if (!armed) return "LOI dong co dang TAT (gui ON)";
    uint32_t ms = arg && *arg ? (uint32_t)atoi(arg) : MAN_MS_DEF;
    if (ms < 50) ms = 50;
    if (ms > MAN_MS_MAX) ms = MAN_MS_MAX;
    apMode = AP_STBY; rudMode = false; wantDir = 0;
    jogDir = (c[0] == 'R') ? 1 : -1; jogUntil = millis() + ms;
    if (millis() < lockUntil) return "LOI motor dang nghi (chay qua lau)";
    if (jogDir > 0 && (rudderEst >= rudLimit || limitStbd())) return "LOI het lai PHAI";
    if (jogDir < 0 && (rudderEst <= -rudLimit || limitPort())) return "LOI het lai TRAI";
    return jogDir > 0 ? "OK quay PHAI" : "OK quay TRAI";
  }
  if (!strcmp(c, "STBY"))   { apMode = AP_STBY; rudMode = false; wantDir = 0; return "OK STANDBY"; }
  if (!strcmp(c, "ACK"))    { alarmMsg[0] = 0; return "OK"; }
  if (!strcmp(c, "CENTER")) { if (!potCal()) rudderEst = 0; iTerm = 0; return potCal() ? "OK (co bien tro: goc lai that)" : "OK banh lai = giua"; }
  if (!strcmp(c, "HDG")) {                    // v4.9: HDG,<do> dat huong mui tau (vd theo la ban tay) -> con quay giu tu do · HDG xem
    static char rh[110];
    if (arg && *arg) {
      if (!imuOk) return "LOI khong co con quay";
      if (apMode == AP_AUTO) return "LOI dang AUTO";
      char* e = NULL; float v = strtof(arg, &e);
      if (e == arg || !(v >= 0.0f && v <= 360.0f)) return "LOI HDG,<0..360>";
      yaw = wrap360(v); headingValid = true; for (int k = 0; k < 16; k++) yawHist[k] = yaw;
      hdgRefMs = millis(); hdgRef = 'T';
      snprintf(rh, sizeof rh, "OK HDG %.1f dat tay - con quay giu toi 30 phut, tau chay thang tren %.1f kn thi tu doi chieu GPS", yaw, MIN_SPEED_KN);
      return rh;
    }
    if (!headingShown()) return imuOk ? "LOI chua co huong goc: chay thang tren 1.5 kn hoac HDG,<do>" : "LOI khong co con quay";
    snprintf(rh, sizeof rh, "OK HDG %.1f nguon %s, doi chieu %lu giay truoc", yaw,
             headingState() == 'G' ? "GPS" : hdgRef == 'T' ? "dat tay" : "con quay giu", (unsigned long)headingAgeS());
    return rh;
  }
  if (!strcmp(c, "IMU")) {                    // v4.8: xem con quay; chua co thi do lai ngay
    static char ri[150];
    if (!imuOk) {
      if (motorDir != 0 || jogDir != 0 || rudMode || apMode == AP_AUTO) return "LOI dang chay motor - dung roi thu lai";
      imuAttach(true); imuTryMs = millis();
    }
    if (imuOk) snprintf(ri, sizeof ri, "OK IMU %s WHO_AM_I=0x%02X dia chi 0x%02X | quay %.2f do/giay | bias %.3f", imuName(imuWho), imuWho, imuAddr, yawRateF, gyroBias);
    else if (imuWhy == 2) snprintf(ri, sizeof ri, "LOI IMU 0x%02X WHO_AM_I=0x%02X co tra loi nhung khong doc duoc con quay", imuSeen, imuWho);
    else snprintf(ri, sizeof ri, "LOI IMU khong thay chip o 0x68/0x69: kiem tra han chan, VCC 3V3, GND, SDA D21, SCL D22, CS noi VCC");
    return ri;
  }
  if (!strcmp(c, "CAL")) {
    if (apMode == AP_AUTO) return "LOI dang AUTO";
    return calibrateGyro() ? "OK da hieu chuan gyro" : "LOI tau dang lac/IMU loi";
  }
  if (!strcmp(c, "AUTO")) {
    if (!armed) return "LOI chua cho phep motor (ARM)";
    if (!imuOk) return "LOI khong co IMU";
    if (!headingTrusted()) return "LOI chua co huong (can GPS toc do > 1.5 kn)";
    alarmMsg[0] = 0; targetHdg = yaw; cmdHdg = yaw; iTerm = 0; wantDir = 0; rudMode = false; rudTarget = rudderEst; rudderCmd = rudderEst; apMode = AP_AUTO;
    return "OK AUTO";
  }
  if (!strcmp(c, "PORT") || !strcmp(c, "STBD")) {
    if (!armed) return "LOI chua cho phep motor (ARM)";
    apMode = AP_STBY; rudMode = false; wantDir = 0;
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
  apMode = AP_STBY; rudMode = false; wantDir = 0;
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
// ============ GPS 5 LAN/GIAY ============
// Lenh cho ca 4 ho chip GPS pho bien; chip nao khong hieu thi bo qua. Moi lan bat nguon gui lai (GPS thuong khong luu).
static void gpsBegin(uint32_t b) { if (b != gpsBaud) GPSSerial.updateBaudRate(b); gpsBaud = b; gps.len = 0; }   // chi doi toc do, khong tat/mo lai cong
static void gpsNmea(const char* body) {
  uint8_t x = 0; for (const char* q = body; *q; q++) x ^= (uint8_t)*q;
  char out[48]; int n = snprintf(out, sizeof(out), "$%s*%02X\r\n", body, x);
  if (n > 0) GPSSerial.write((const uint8_t*)out, (size_t)n);
}
static void gpsUbx(uint8_t cls, uint8_t id, const uint8_t* pl, uint16_t len) {
  uint8_t h[6] = {0xB5, 0x62, cls, id, (uint8_t)(len & 0xFF), (uint8_t)(len >> 8)}, a = 0, b = 0;
  for (int i = 2; i < 6; i++) { a += h[i]; b += a; }
  for (uint16_t i = 0; i < len; i++) { a += pl[i]; b += a; }
  uint8_t ck[2] = {a, b};
  GPSSerial.write(h, 6); if (len) GPSSerial.write(pl, len); GPSSerial.write(ck, 2);
}
static void put32(uint8_t* q, uint32_t v) { q[0] = v; q[1] = v >> 8; q[2] = v >> 16; q[3] = v >> 24; }
static void gpsSendBaud(uint32_t b) {
  uint8_t prt[20] = {1, 0, 0, 0, 0xD0, 0x08, 0, 0, 0, 0, 0, 0, 0x07, 0x00, 0x03, 0x00, 0, 0, 0, 0};
  put32(prt + 8, b); gpsUbx(0x06, 0x00, prt, 20);                 // u-blox 6/7/8: UBX-CFG-PRT
  uint8_t vs[12] = {0, 1, 0, 0, 0x01, 0x00, 0x52, 0x40, 0, 0, 0, 0};
  put32(vs + 8, b); gpsUbx(0x06, 0x8A, vs, 12);                    // u-blox M9/M10: CFG-VALSET CFG-UART1-BAUDRATE
  char q[24];
  snprintf(q, sizeof(q), "PMTK251,%lu", (unsigned long)b); gpsNmea(q);   // MTK, Quectel L76/L80/L86
  int code = b == 4800 ? 0 : b == 9600 ? 1 : b == 19200 ? 2 : b == 38400 ? 3 : b == 57600 ? 4 : 5;
  snprintf(q, sizeof(q), "PCAS01,%d", code); gpsNmea(q);          // CASIC: ATGM336H, Quectel L76K
  GPSSerial.flush();
}
static void gpsSendRate(uint8_t hz) {
  uint16_t ms = 1000 / hz;
  uint8_t rt[6] = {(uint8_t)ms, (uint8_t)(ms >> 8), 1, 0, 1, 0};
  gpsUbx(0x06, 0x08, rt, 6);                                       // UBX-CFG-RATE
  uint8_t vs[10] = {0, 1, 0, 0, 0x01, 0x00, 0x21, 0x30, (uint8_t)ms, (uint8_t)(ms >> 8)};
  gpsUbx(0x06, 0x8A, vs, 10);                                      // CFG-VALSET CFG-RATE-MEAS
  char q[24];
  snprintf(q, sizeof(q), "PMTK220,%u", ms); gpsNmea(q);
  snprintf(q, sizeof(q), "PCAS02,%u", ms); gpsNmea(q);
  GPSSerial.flush();
}
// v4.3: bat THEM he ve tinh + che do tau bien cho ca 4 ho chip (chip nao khong hieu thi bo qua / tu choi -> giu nguyen)
static void gpsSendGnss() {
  gnssBefore = gnssMask(10000);                // he dang thay truoc khi doi: chi THEM, khong bo he nao
  const bool bdOnly = gnssMode == 2 || (gnssMode == 1 && (gnssBefore & 8) && !(gnssBefore & 2));   // uu tien / dang chay BeiDou: giu BeiDou
  // u-blox 8/M8 UBX-CFG-GNSS: GPS + Galileo + GLONASS (hoac BeiDou neu chip dang dung BeiDou) + SBAS, QZSS. M8 chay toi da
  // GPS/Galileo cung BeiDou HOAC GLONASS: giu he dang co, them Galileo (cung tan so GPS). Firmware cu khong co Galileo -> NAK.
  uint8_t gnss[4 + 6 * 8] = {0, 0, 0xFF, 6,
    0, 8, 16, 0, 0x01, 0x00, 0x01, 0x00,       // GPS L1C/A
    1, 1, 3, 0, 0x01, 0x00, 0x01, 0x00,        // SBAS
    2, 4, 8, 0, 0x01, 0x00, 0x01, 0x00,        // Galileo E1
    3, 8, 16, 0, 0x00, 0x00, 0x01, 0x00,       // BeiDou: tat (M8 khong chay cung GLONASS)
    5, 0, 3, 0, 0x01, 0x00, 0x01, 0x00,        // QZSS L1C/A
    6, 8, 14, 0, 0x01, 0x00, 0x01, 0x00};      // GLONASS L1
  if (bdOnly) {                                // BeiDou bat, GLONASS tat. Gui truoc ban khong Galileo (firmware cu van nhan)
    gnss[4 + 3 * 8 + 4] = 0x01; gnss[4 + 5 * 8 + 4] = 0x00;
    gnss[4 + 2 * 8 + 4] = 0x00; gpsUbx(0x06, 0x3E, gnss, sizeof gnss); gnss[4 + 2 * 8 + 4] = 0x01;
  }
  gpsUbx(0x06, 0x3E, gnss, sizeof gnss);
  uint8_t nav5[36] = {0x01, 0x00, 5};          // UBX-CFG-NAV5: chi doi dynModel = 5 (Sea - tau bien)
  gpsUbx(0x06, 0x24, nav5, sizeof nav5);
  static const uint8_t dyn[9] = {0, 1, 0, 0, 0x21, 0x00, 0x11, 0x20, 5};   // M9/M10 CFG-VALSET CFG-NAVSPG-DYNMODEL = 5 (Sea)
  gpsUbx(0x06, 0x8A, dyn, sizeof dyn);
  // M9/M10: bat ca 4 he (M10 mac dinh tat GLONASS). Khong dung khoa B1C / L1S (M10 ROM 5.00 tu choi ca tin)
  static const uint8_t sig[4 + 10 * 5] = {0, 1, 0, 0,
    0x1F, 0x00, 0x31, 0x10, 1,  0x01, 0x00, 0x31, 0x10, 1,    // GPS_ENA, GPS_L1CA_ENA
    0x21, 0x00, 0x31, 0x10, 1,  0x07, 0x00, 0x31, 0x10, 1,    // GAL_ENA, GAL_E1_ENA
    0x22, 0x00, 0x31, 0x10, 1,  0x0D, 0x00, 0x31, 0x10, 1,    // BDS_ENA, BDS_B1_ENA
    0x24, 0x00, 0x31, 0x10, 1,  0x12, 0x00, 0x31, 0x10, 1,    // QZSS_ENA, QZSS_L1CA_ENA
    0x25, 0x00, 0x31, 0x10, 1,  0x18, 0x00, 0x31, 0x10, 1};   // GLO_ENA, GLO_L1_ENA
  gpsUbx(0x06, 0x8A, sig, sizeof sig);
  if (gnssMode == 2) gpsNmea("PMTK353,1,0,0,0,1");        // MTK/Quectel L76: uu tien BeiDou = GPS + BeiDou
  else if (gnssMode == 3 || !(gnssBefore & 8)) gpsNmea("PMTK353,1,1,1,0,0");   // GPS + GLONASS + Galileo (BeiDou khong chay cung 2 he kia)
  gpsNmea("PCAS04,7");                         // CASIC ATGM336H/L76K: GPS + BeiDou + GLONASS
  gpsNmea("PCAS11,4");                         // CASIC: che do tau bien (ban firmware nao co)
  ubxVer[0] = 0; gpsUbx(0x0A, 0x04, NULL, 0);  // UBX-MON-VER: hoi loai chip, phien ban firmware
  GPSSerial.flush();
  ubxNav5 = mtk353 = -1; ubxValOk = ubxValNak = ubxGnssOk = ubxGnssNak = 0; gnssT = millis(); if (!gnssT) gnssT = 1; gnssReported = 0;
}
// khong chan: motor, web, TCP van chay trong luc do / doi toc do GPS
static void gpsTask(uint32_t now) {
  const uint8_t NB = sizeof(GPS_BAUDS) / sizeof(GPS_BAUDS[0]);
  switch (gpsSt) {
    case G_SCAN:
      if (gpsLines >= 2 && now - gpsLineMs < 1500) {
        Serial.printf("# GPS: co du lieu o %lu baud\r\n", (unsigned long)gpsBaud);
        if (gpsRateHz <= 1 || gpsCfgDone) { gpsSt = G_RUN; gpsT0 = now; break; }
        if (gpsBaud == GPS_FAST_BAUD) { if (gnssMode) { gpsSendGnss(); gpsSt = G_GNSS; } else { gpsSendRate(gpsRateHz); gpsSt = G_MEASURE; } gpsT0 = now; break; }
        gpsPrevBaud = gpsBaud; gpsSendBaud(GPS_FAST_BAUD); gpsSt = G_SWITCH; gpsT0 = now;
      } else if (now - gpsT0 > 1500) {                             // chua thay gi: thu toc do cong khac
        gpsBaudI = (gpsBaudI + 1) % NB; gpsBegin(GPS_BAUDS[gpsBaudI]); gpsLines = 0; gpsT0 = now;
      }
      break;
    case G_SWITCH:
      if (now - gpsT0 > 200) { gpsBegin(GPS_FAST_BAUD); gpsLines = 0; gpsT0 = now; gpsSt = G_VERIFY; }
      break;
    case G_VERIFY:
      if (gpsLines >= 2) { if (gnssMode) { gpsSendGnss(); gpsSt = G_GNSS; } else { gpsSendRate(gpsRateHz); gpsSt = G_MEASURE; } gpsT0 = now; }
      else if (now - gpsT0 > 2500) {                               // GPS khong doi toc do cong: ve lai nhu cu
        gpsBegin(gpsPrevBaud); gpsLines = 0; gpsCfgDone = true; gpsHz = 1; gpsSt = G_RUN; gpsT0 = now;
        Serial.println("# GPS: module khong nhan lenh doi toc do cong - giu nguyen (thuong 1 lan/giay)");
      }
      break;
    case G_GNSS:                                                     // u-blox M8 khoi dong lai phan GNSS ~1 s sau khi doi he
      if (now - gpsT0 > 1500) { gpsSendRate(gpsRateHz); gpsSt = G_MEASURE; gpsT0 = now; }
      break;
    case G_MEASURE:
      if (now - gpsT0 < 700) gpsRmc0 = gpsRmc;                     // cho GPS doi xong
      else if (now - gpsT0 >= 3700) {
        float h = (gpsRmc - gpsRmc0) / 3.0f; gpsHz = h >= 1.5f ? roundf(h) : h; gpsCfgDone = true; gpsSt = G_RUN; gpsT0 = now;
        Serial.printf("# GPS: %lu baud, %.1f lan/giay%s\r\n", (unsigned long)gpsBaud, gpsHz, gpsHz < 1.5f ? " (module khong nhan lenh tan so)" : "");
      }
      break;
    case G_RUN:
      if (gnssReported < 2 && now - (gnssT ? gnssT : gpsT0) > (gnssReported ? 120000UL : 25000UL)) { gnssReported++; gnssReport(); }   // 25 s, 2 phut sau
      if (now - gpsLineMs > 8000 && now - gpsT0 > 8000) {          // mat het du lieu (rut GPS, GPS khoi dong lai): do lai
        Serial.println("# GPS: mat du lieu - do lai toc do cong");
        gpsCfgDone = false; gpsHz = 0; gpsBaudI = 0; gpsBegin(GPS_BAUDS[0]); gpsLines = 0; gpsSt = G_SCAN; gpsT0 = now; gnssT = 0; gnssReported = 0; memset(gnssView, 0, sizeof gnssView); ubxVer[0] = 0;
      }
      break;
  }
}
// ============ CONG MAY AIS (v4.4) ============
// MMSI tu cau !AIVDO (ban tin tau minh, 1 phan): 30 bit sau 8 bit dau cua noi dung 6-bit
static uint32_t aisMmsiOf(const char* line) {
  const char* f1 = nmeaField(line, 1), *f2 = nmeaField(line, 2), *f5 = nmeaField(line, 5);
  if (!f1 || !f2 || !f5 || atoi(f1) != 1) return 0;
  uint64_t acc = 0; int nb = 0;
  for (const char* q = f5; *q && *q != ',' && nb < 38; q++) {
    int v = *q - 48; if (v > 40) v -= 8; if (v < 0 || v > 63) return 0;
    acc = (acc << 6) | (uint64_t)v; nb += 6;
  }
  if (nb < 38) return 0;
  return (uint32_t)((acc >> (nb - 38)) & 0x3FFFFFFFULL);
}
// tra ve false = khong chuyen tiep cau nay
static bool onAisLine(const char* line) {
  uint32_t now = millis();
  aisLines++; aisLineMs = now;
  if (line[0] == '!' && strlen(line) > 6) {
    if (!strncmp(line + 3, "VDM", 3)) aisVdm++;
    else if (!strncmp(line + 3, "VDO", 3)) { aisVdoMs = now; uint32_t m = aisMmsiOf(line); if (m) aisMmsi = m; }
    return true;
  }
  // may dinh vi co AIS (vd Shunhang SH-788A) gui ca vi tri cua no: khi GPS rieng cua ESP32 dang tot thi bo, de ung dung khong
  // bi hai nguon vi tri nhay qua lai; GPS rieng mat thi dung vi tri cua may AIS
  static const char* const POS[] = {"RMC", "GGA", "GLL", "VTG", "GSA", "GSV", "ZDA", "GNS"};
  if (line[0] == '$' && line[1] != 'P' && strlen(line) > 6 && gpsFixOk && now - gpsLineMs < 3000)
    for (const char* k : POS) if (!strncmp(line + 3, k, 3)) { aisDrop++; return false; }
  return true;
}
static int aisText(char* b, size_t n) {
  uint32_t now = millis();
  int w = snprintf(b, n, "%lu baud (%s) | tau khac %.0f ban tin/phut | ", (unsigned long)aisBaud,
                   !aisAuto ? "co dinh" : aisLock ? "tu do" : "dang do", aisPerMin);
  if (aisVdoMs && now - aisVdoMs < 90000) w += snprintf(b + w, n - w, "tau minh DANG PHAT%s", "");
  else w += snprintf(b + w, n - w, "chua thay tau minh phat (cau VDO)");
  if (aisMmsi) w += snprintf(b + w, n - w, ", MMSI %09lu", (unsigned long)aisMmsi);
  return w;
}
static void aisTask(uint32_t now) {
  if (now - aisRepT >= 60000) {                // moi phut: dem ban tin, bao tinh trang
    aisPerMin = (aisVdm - aisVdm0) * 60000.0f / (float)(now - aisRepT ? now - aisRepT : 1); aisVdm0 = aisVdm;
    if (aisRepT && (aisLock || aisVdm)) { char t[160]; aisText(t, sizeof t); Serial.printf("# AIS: %s\r\n", t); }
    aisRepT = now;
  }
  if (!aisAuto) return;
  const uint8_t NB = sizeof(AIS_BAUDS) / sizeof(AIS_BAUDS[0]);
  if (aisLock) {
    if (now - aisLineMs > 120000) { aisLock = false; aisLines = 0; aisT0 = now; Serial.println("# AIS: 2 phut khong co du lieu - do lai toc do cong"); }
    return;
  }
  if (aisLines >= 2 && now - aisLineMs < 1500) {
    aisLock = true; Serial.printf("# AIS: co du lieu o %lu baud\r\n", (unsigned long)aisBaud);
    if (aisBaud != aisSaved) { aisSaved = aisBaud; prefs.putInt("aisb", (int32_t)aisBaud); }
    return;
  }
  if (now - aisT0 > (aisBaud == aisSaved ? 6000UL : 2500UL)) {   // toc do da nho: cho lau hon
    aisBi = (aisBi + 1) % NB; aisBaud = AIS_BAUDS[aisBi];
    AISSerial.updateBaudRate(aisBaud); ais.len = 0; aisLines = 0; aisT0 = now;
  }
}
static void gpsNmea(const char* body);
static void pollPort(NmeaPort& p) {
  int budget = 512;
  while (p.serial->available() && budget-- > 0) {
    char c = (char)p.serial->read();
    if (&p == &gps) ubxScan((uint8_t)c);
    if (c == '$' || c == '!') { p.len = 0; p.buf[p.len++] = c; }
    else if (c == '\r' || c == '\n') {
      if (p.len > 0) {
        p.buf[p.len] = 0;
        if (checksumOk(p.buf, p.len)) {
          p.ok++;
          if (&p == &gps) {
            gpsLines++; gpsLineMs = millis();
            if (p.len > 6 && !strncmp(p.buf + 3, "RMC", 3)) gpsRmc++;
            onGpsLine(p.buf);
          }
          if (&p == &ais && !onAisLine(p.buf)) { p.len = 0; continue; }   // cau vi tri cua may AIS khi GPS rieng dang tot: bo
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
<div><button class="w" onclick="c('IMU')">Kiem tra con quay</button></div>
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
$('m').textContent=j.mode+(j.rmode?' (ung dung giu goc lai)':'');$('a').textContent=j.armed?'MO':'TAT';$('al').textContent=j.alarm;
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
  char b[900];
  uint32_t now = millis();
  char gq[48]; gnssText(gq, sizeof gq, false);  // v4.3: "GP9 GL7 BD12"
  long jogLeft = (jogDir != 0 && (int32_t)(jogUntil - now) > 0) ? (long)(jogUntil - now) : 0;
  snprintf(b, sizeof(b),
           "{\"fw\":\"v4.9\",\"mode\":\"%s\",\"armed\":%d,\"hdg\":%.1f,\"tgt\":%.1f,\"rud\":%.1f,\"cmd\":%.1f,"
           "\"sog\":%.1f,\"hdgOk\":%d,\"imu\":%d,\"gps\":%d,\"motor\":%d,\"jog\":%ld,\"lock\":%d,\"lim\":%.0f,"
           "\"hs\":\"%c\",\"hAge\":%lu,\"rmode\":%d,\"rtgt\":%.1f,\"rspd\":%.1f,\"rspdL\":%.1f,\"rlag\":%u,\"pot\":%d,\"sats\":%u,\"hdop\":%.1f,\"gnss\":\"%s\",\"aisB\":%lu,\"aisN\":%.0f,\"aisTx\":%d,\"aisMmsi\":%lu,\"lora\":%d,\"phao\":%u,\"rot\":%.2f,\"gcorr\":%.3f,\"ghz\":%.1f,\"gbaud\":%lu,\"boot\":\"%s\",\"up\":%lu,\"alarm\":\"%s\"}",
           apMode == AP_AUTO ? "AUTO" : "STBY", armed ? 1 : 0, yaw, targetHdg, rudderEst, rudMode ? rudTarget : rudderCmd,
           sogKn, headingTrusted() ? 1 : 0, imuOk ? 1 : 0, gpsFixOk ? 1 : 0, motorDir, jogLeft,
           (int32_t)(lockUntil - now) > 0 ? 1 : 0, rudLimit,
           headingState(), (unsigned long)headingAgeS(), rudMode ? 1 : 0, rudTarget, rudRate, rudRateL, (unsigned)motorLagMs, potCal() ? 1 : 0, (unsigned)(gpsGgaMs && now - gpsGgaMs < 5000 ? gpsSats : 0), gpsHdop, gq, (unsigned long)aisBaud, aisPerMin, aisVdoMs && now - aisVdoMs < 90000 ? 1 : 0, (unsigned long)aisMmsi, lSt != L_OFF ? 1 : 0, phN, yawRateF, gyroCorr, gpsHz, (unsigned long)gpsBaud,
           resetText(esp_reset_reason()), (unsigned long)(now / 1000), alarmMsg);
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
// nut STANDBY tren tau: dung motor, thoat AUTO va TAT dong co -> ung dung dang lai tu dong cung phai ve STBY
// (muon chay lai phai bam MO DONG CO tren ung dung / gui ON)
static void buttonTask(uint32_t now) {
  static uint32_t lowSince = 0;
  if (digitalRead(STBY_BUTTON_PIN) == LOW) {
    if (lowSince == 0) lowSince = now;
    if (now - lowSince > 50 && (armed || apMode == AP_AUTO || jogDir != 0)) {
      apMode = AP_STBY; armed = false; motorStopNow(); setAlarm("Nut STANDBY: da TAT dong co");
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
  Serial.printf("\r\n# Khoi dong v4.9 | ly do: %s\r\n", resetText(esp_reset_reason()));   // in ngay, truoc moi viec khac
  Serial.flush();

  if (MOTOR_MODE == MOTOR_IN1_IN2) { ledcAttach(MOTOR_PIN_A, MOTOR_PWM_HZ, 8); ledcAttach(MOTOR_PIN_B, MOTOR_PWM_HZ, 8); }
  else ledcAttach(MOTOR_PIN_A, MOTOR_PWM_HZ, 8);
  motorOutput(0);

  for (int i = 0; i < 6; i++) { digitalWrite(LED_PIN, i & 1 ? LOW : HIGH); delay(150); }
  digitalWrite(LED_PIN, LOW);
  delay(800);

  Serial.println();
  Serial.println("# ESP32 GPS + AIS + MAY LAI v4.9");
  Serial.printf("# Ly do khoi dong: %s\r\n", resetText(esp_reset_reason()));
  prefs.begin("maylai", false);
  rudRate = prefs.getFloat("rspd", RUDDER_RATE_DEF);
  rudRateL = prefs.getFloat("rspdL", rudRate);            // v4.2: chua co thi bang chieu phai
  gnssMode = (uint8_t)prefs.getUShort("gnss", 1); if (gnssMode > 3) gnssMode = 1;   // v4.3
  rudLimit = prefs.getFloat("rlim", RUDDER_LIMIT_DEF);
  motorLagMs = prefs.getUShort("rlag", MOTOR_LAG_DEF);
  potPort = prefs.getInt("pP", -1); potMid = prefs.getInt("pC", -1); potStbd = prefs.getInt("pS", -1);
  potPortDeg = prefs.getFloat("pPd", 35); potStbdDeg = prefs.getFloat("pSd", 35);
  if (USE_RUDDER_POT) { analogReadResolution(12); pinMode(RUDDER_POT_PIN, INPUT); }
  Serial.printf("# Banh lai: phai %.1f / trai %.1f do/giay, gioi han %.0f do, tre motor %u ms, bien tro: %s\r\n", rudRate, rudRateL, rudLimit, (unsigned)motorLagMs,
                !USE_RUDDER_POT ? "khong" : potCal() ? "da hieu chinh" : "CHUA hieu chinh (RCAL,P / RCAL,C / RCAL,S)");

  Wire.begin(IMU_SDA, IMU_SCL);
  Wire.setClock(100000);                       // v4.8: 100 kHz (day dupont dai van doc on dinh; 50 lan/giay chi can rat it)
  if (!imuAttach(true)) {
    if (imuWhy == 2) Serial.printf("# IMU 0x%02X co tra loi nhung KHONG doc duoc con quay (WHO_AM_I=0x%02X) - lenh IMU de xem lai\r\n", imuSeen, imuWho);
    else Serial.println("# IMU KHONG TIM THAY (kiem tra han chan, VCC 3V3, GND, SDA=D21, SCL=D22, CS noi VCC) - 5 giay tu do lai");
  }
  imuTryMs = millis();

  apOk = startWiFi();
  nmeaServer.begin();
  nmeaServer.setNoDelay(true);
  web.on("/cmd", HTTP_OPTIONS, webPre);       // phai dang ky truoc cac trang HTTP_ANY
  web.on("/status", HTTP_OPTIONS, webPre);
  web.on("/phao", HTTP_OPTIONS, webPre);
  web.on("/phao.jpg", HTTP_OPTIONS, webPre);
  web.on("/", webRoot);
  web.on("/cmd", webCmd);
  web.on("/status", webStatus);
  web.on("/phao", webPhao);
  web.on("/phao.jpg", webPhaoJpg);
  web.begin();

  GPSSerial.setRxBufferSize(1024);
  AISSerial.setRxBufferSize(1024);
  GPSSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  gpsBaud = GPS_BAUD; gpsT0 = millis();
  { esp_reset_reason_t rr = esp_reset_reason();
    if (rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT) {
      gpsRateHz = 1; Serial.println("# GPS: lan truoc ESP32 bi loi -> lan nay giu nguyen GPS (1 lan/giay)");
    } }
  aisSaved = (uint32_t)prefs.getInt("aisb", 0); aisAuto = prefs.getInt("aisf", 0) == 0;
  for (uint8_t i = 0; i < sizeof(AIS_BAUDS) / sizeof(AIS_BAUDS[0]); i++) if (AIS_BAUDS[i] == aisSaved) { aisBi = i; aisBaud = aisSaved; }
  if (!aisAuto && aisSaved) aisLock = true;
  aisT0 = millis();
  AISSerial.begin(aisBaud, SERIAL_8N1, AIS_RX, AIS_TX);
  loraBegin();
}

void loop() {
  uint32_t now = millis();
  acceptClients();
  readClientCommands();
  readSerialCommands();
  gpsTask(now);
  pollPort(gps);
  aisTask(now);
  loraTask(now);
  loraPeriodic(now);
  pollPort(ais);
  web.handleClient();
  imuTask(now);
  imuRetryTask(now);
  controlTask(now);
  motorTask(now);
  buttonTask(now);
  updateLed();

  static uint32_t lastRetry = 0;
  if (!apOk && now - lastRetry >= 5000) { lastRetry = now; apOk = startWiFi(); if (apOk) web.begin(); }

  static uint32_t lastFast = 0;
  if (now - lastFast >= 100) {                 // 10 lan/giay: toc do quay (con quay) + huong cho ung dung 3.6
    lastFast = now;
    char body[40];
    if (imuOk) { snprintf(body, sizeof(body), "TIROT,%.1f,A", yawRateF * 60.0f); sendSentence(body); }
    if (headingShown()) { snprintf(body, sizeof(body), "HCHDT,%.1f,T", yaw); sendSentence(body); }   // v4.9: ca khi tau cham/dung
  }
  static uint32_t lastOut = 0;
  if (now - lastOut >= 1000) {
    lastOut = now;
    char body[100];
    // PAPS,che do,huong,huong dat,banh lai,dong co mo,canh bao,motor L/R/S,IMU,phien ban,giu goc lai (R/-),
    //      v4.9: nguon huong (G GPS / Q con quay giu / T dat tay / - chua co), so giay tu lan doi chieu cuoi
    snprintf(body, sizeof(body), "PAPS,%s,%.1f,%.1f,%.1f,%d,%d,%c,%d,4,%c,%c,%lu",
             apMode == AP_AUTO ? "AUTO" : "STBY", yaw, targetHdg, rudderEst, armed ? 1 : 0, alarmMsg[0] ? 1 : 0,
             motorDir > 0 ? 'R' : motorDir < 0 ? 'L' : 'S', imuOk ? 1 : 0, rudMode ? 'R' : '-', headingState(), (unsigned long)headingAgeS());
    sendSentence(body);
  }

  static uint32_t lastStatus = 0;
  if (now - lastStatus >= 10000) {
    lastStatus = now;
    Serial.printf("# Khoi dong lan truoc do: %s | chay duoc %lu giay\r\n", resetText(esp_reset_reason()), (unsigned long)(now / 1000));
    Serial.printf("# WiFi:%s | May noi WiFi:%d | Client TCP:%d | GPS %lu baud %.1f lan/giay ok:%lu loi:%lu | AIS ok:%lu loi:%lu\r\n",
                  apOk ? "BAT" : "LOI", WiFi.softAPgetStationNum(), countClients(), (unsigned long)gpsBaud, gpsHz,
                  (unsigned long)gps.ok, (unsigned long)gps.bad, (unsigned long)ais.ok, (unsigned long)ais.bad);
    char imuS[24];
    if (imuOk) snprintf(imuS, sizeof imuS, "OK");
    else if (imuWhy == 2) snprintf(imuS, sizeof imuS, "LOI(chip 0x%02X)", imuWho);
    else snprintf(imuS, sizeof imuS, "LOI(khong thay)");
    Serial.printf("# LAI:%s%s dong co:%s | huong:%.1f%s dat:%.1f banhlai:%.1f->%.1f | sog:%.1f cog:%.1f | IMU:%s bias:%.3f sua:%.3f | %s\r\n",
                  apMode == AP_AUTO ? "AUTO" : "STBY", rudMode ? " (ung dung giu goc lai)" : "", armed ? "BAT" : "TAT", yaw, headingTrusted() ? "" : headingShown() ? (hdgRef == 'T' ? "(con quay, dat tay)" : "(con quay giu)") : "(chua tin)",
                  targetHdg, rudderEst, rudMode || apMode == AP_AUTO ? rudTarget : rudderEst, sogKn, cogDeg, imuS, gyroBias, gyroCorr, alarmMsg);
  }
}
