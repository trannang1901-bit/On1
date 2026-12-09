/*
  ESP32 - Chương trình THỬ WiFi tối thiểu (không GPS, không AIS)
  - LED D2 nháy nhanh (0,2 giây)  = chương trình đang chạy
  - WiFi phát ra tên:  ESP32-TEST   mật khẩu: 12345678
  - Serial 115200 in trạng thái mỗi 2 giây
*/
#include <WiFi.h>
#include "esp_system.h"

void setup() {
  pinMode(2, OUTPUT);
  Serial.begin(115200);
  delay(1500);
  Serial.println();
  Serial.printf("# TEST WiFi - ly do khoi dong (so): %d\r\n", (int)esp_reset_reason());
  // 1=bat nguon 3=phan mem 4=panic 9=sut nguon

  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP("ESP32-TEST", "12345678");
  Serial.printf("# softAP: %s | IP: %s\r\n", ok ? "OK" : "LOI", WiFi.softAPIP().toString().c_str());
}

void loop() {
  static uint32_t t = 0, t2 = 0;
  static bool s = false;
  if (millis() - t >= 200) { t = millis(); s = !s; digitalWrite(2, s); }
  if (millis() - t2 >= 2000) {
    t2 = millis();
    Serial.printf("# chay %lus | may noi WiFi: %d\r\n",
                  (unsigned long)(millis() / 1000), WiFi.softAPgetStationNum());
  }
}
