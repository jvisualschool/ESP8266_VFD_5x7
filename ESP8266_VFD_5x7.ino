#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <time.h>

// --- Wi-Fi 및 API 설정 ---
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* weather_api_key = "YOUR_OPENWEATHERMAP_API_KEY";
const char* city = "Seoul,KR";

// --- OLED 설정 ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- VFD 핀 설정 ---
#define VFD_CS  D7
#define VFD_CLK D1
#define VFD_SDI D2

// --- NTP 시간 설정 ---
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 32400, 60000);

// --- 상세 정보 저장 구조체 ---
struct WeatherData {
  String desc;
  float temp;
  int humidity;
  int pressure;
  float windSpeed;
  int windDeg;
  float visibility; 
  String sunrise;
  String sunset;
  int clouds;
};

WeatherData w;
unsigned long lastWeatherUpdate = 0;
const unsigned long WEATHER_UPDATE_INTERVAL = 600000; 

// --- 전역 변수 ---
unsigned char currentBrightness = 0xFF; 
int currentPage = 0;
unsigned long lastPageSwitch = 0;

// ==========================================
// VFD 제어 함수
// ==========================================
void write_vfd(unsigned char w_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(VFD_CLK, LOW);
    digitalWrite(VFD_SDI, (w_data & 0x01) ? HIGH : LOW);
    w_data >>= 1;
    delayMicroseconds(50);
    digitalWrite(VFD_CLK, HIGH);
    delayMicroseconds(50);
  }
}

void vfd_show(void) {
  digitalWrite(VFD_CS, LOW);
  write_vfd(0xE8);
  digitalWrite(VFD_CS, HIGH);
  delayMicroseconds(20);
}

void vfd_cmd(unsigned char command) {
  digitalWrite(VFD_CS, LOW);
  write_vfd(command);
  digitalWrite(VFD_CS, HIGH);
  delayMicroseconds(20);
}

void vfd_set_brightness(unsigned char level) {
  currentBrightness = level;
  if (currentBrightness < 0x01) currentBrightness = 0x01;
  digitalWrite(VFD_CS, LOW);
  write_vfd(0xE4); 
  delayMicroseconds(10);
  write_vfd(currentBrightness);
  digitalWrite(VFD_CS, HIGH);
  delayMicroseconds(20);
}

void vfd_init() {
  vfd_cmd(0xE0); vfd_cmd(0x0F); 
  vfd_set_brightness(0xFF); 
  vfd_cmd(0xE8); 
}

void vfd_fade_in() {
  for (int i = 1; i <= 255; i += 15) {
    vfd_set_brightness(i);
    delay(20);
  }
  vfd_set_brightness(255);
}

void vfd_fade_out() {
  for (int i = 255; i >= 1; i -= 15) {
    vfd_set_brightness(i);
    delay(20);
  }
  vfd_set_brightness(1);
}

void vfd_print(unsigned char x, const char *str) {
  digitalWrite(VFD_CS, LOW);
  write_vfd(0x20 + x);
  int count = 0;
  while (*str && count < 16) {
    write_vfd(*str++);
    count++;
  }
  // 남은 공간 공백 채우기
  while (count < 16) {
    write_vfd(' ');
    count++;
  }
  digitalWrite(VFD_CS, HIGH);
  vfd_show();
}

void vfd_scroll_text(String text, int speed) {
  String displayMsg = "                " + text + "                ";
  for (int i = 0; i < displayMsg.length() - 16; i++) {
    vfd_print(0, displayMsg.substring(i, i + 16).c_str());
    delay(speed);
  }
}

// ==========================================
// 정보 수집 및 유틸리티
// ==========================================
String formatUnixTime(long timestamp) {
  time_t rawtime = timestamp;
  struct tm * ti;
  ti = localtime(&rawtime);
  char buf[6];
  sprintf(buf, "%02d:%02d", (ti->tm_hour + 9) % 24, ti->tm_min);
  return String(buf);
}

void updateWeather() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;
    String url = "http://api.openweathermap.org/data/2.5/weather?q=" + String(city) + "&units=metric&appid=" + String(weather_api_key);
    http.begin(client, url);
    if (http.GET() > 0) {
      DynamicJsonDocument doc(2048);
      deserializeJson(doc, http.getString());
      w.desc = (const char*)doc["weather"][0]["main"];
      w.temp = doc["main"]["temp"];
      w.humidity = doc["main"]["humidity"];
      w.pressure = doc["main"]["pressure"];
      w.windSpeed = doc["wind"]["speed"];
      w.windDeg = doc["wind"]["deg"];
      w.visibility = (int)doc["visibility"] / 1000.0;
      w.sunrise = formatUnixTime((long)doc["sys"]["sunrise"]);
      w.sunset = formatUnixTime((long)doc["sys"]["sunset"]);
      w.clouds = doc["clouds"]["all"];
    }
    http.end();
  }
}

// ==========================================
// 시스템 셋업
// ==========================================
void setup() {
  Serial.begin(115200);
  pinMode(VFD_CS, OUTPUT); pinMode(VFD_CLK, OUTPUT); pinMode(VFD_SDI, OUTPUT);
  digitalWrite(VFD_CS, HIGH); digitalWrite(VFD_CLK, HIGH); digitalWrite(VFD_SDI, HIGH);

  Wire.begin(D5, D6);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println("SYSTEM BOOTING...");
  display.display();

  vfd_init();
  
  // 1. 카운트다운 (10-1)
  for (int i = 10; i > 0; i--) {
    char buf[17];
    sprintf(buf, "COUNTDOWN: %d    ", i);
    vfd_print(0, buf);
    delay(1000);
  }

  // 2. 인트로 스크롤
  vfd_scroll_text("HELLO WORLD! VFD = Vacuum Fluorescent Display", 150);
  
  vfd_print(0, "WiFi Connecting ");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { 
    delay(500); 
    Serial.print("."); 
  }
  
  vfd_print(0, "Update Weather  ");
  timeClient.begin();
  updateWeather();
  lastWeatherUpdate = millis();
}

// ==========================================
// 메인 루프
// ==========================================
void loop() {
  unsigned long now = millis();
  timeClient.update();
  
  if (now - lastWeatherUpdate > WEATHER_UPDATE_INTERVAL) {
    updateWeather();
    lastWeatherUpdate = now;
  }

  // OLED 상단 상시 정보
  display.clearDisplay();
  display.setCursor(0,0);
  display.print(timeClient.getFormattedTime());
  display.setCursor(80,0);
  display.print(WiFi.RSSI()); display.print("dBm");
  display.drawLine(0, 10, 128, 10, WHITE);

  // VFD 페이지 전환 처리 (페이드 효과 포함)
  if (now - lastPageSwitch > 4000) {
    vfd_fade_out();
    currentPage = (currentPage + 1) % 15;
    
    char vfdBuf[17] = "                ";
    switch(currentPage) {
      case 0:  sprintf(vfdBuf, "TIME: %s", timeClient.getFormattedTime().c_str()); break;
      case 1:  sprintf(vfdBuf, "MPU: ESP8266    "); break;
      case 2:  sprintf(vfdBuf, "CPU: 32-bit RISC"); break;
      case 3:  sprintf(vfdBuf, "CLK: 80~160 MHz "); break;
      case 4:  sprintf(vfdBuf, "WiFi: 802.11 bgn"); break;
      case 5:  sprintf(vfdBuf, "WPA/WPA2 Secure "); break;
      case 6:  sprintf(vfdBuf, "Volt: 2.7V~3.6V "); break;
      case 7:  sprintf(vfdBuf, "RAM: 50KB+ Int  "); break;
      case 8:  sprintf(vfdBuf, "Flash: Max 16MB "); break;
      case 9:  sprintf(vfdBuf, "GPIO: 17 Pins   "); break;
      case 10: sprintf(vfdBuf, "STA/AP/Both Mode"); break;
      case 11: sprintf(vfdBuf, "Net: %-11s", ssid); break;
      case 12: sprintf(vfdBuf, "SEL %.1fC %d%%", w.temp, w.humidity); break;
      case 13: sprintf(vfdBuf, "P: %dhPa W:%.1f", w.pressure, w.windSpeed); break;
      case 14: sprintf(vfdBuf, "Up:%s Dn:%s", w.sunrise.c_str(), w.sunset.c_str()); break;
    }
    vfd_print(0, vfdBuf);
    vfd_fade_in();
    lastPageSwitch = now;
  }

  // OLED 하단 상세 정보 (현재 VFD 페이지 동기화)
  display.setCursor(0, 15);
  display.setTextSize(1);
  if (currentPage < 12) {
    display.println("[SYSTEM SPECS]");
    display.println("Core: Xtensa L106");
    display.printf("Heap: %d KB\n", ESP.getFreeHeap()/1024);
    display.printf("ChipID: %X\n", ESP.getChipId());
    display.printf("WiFi: %s\n", ssid);
  } else {
    display.println("[SEOUL WEATHER]");
    display.printf("Temp: %.1f C\n", w.temp);
    display.printf("Hum:  %d %%\n", w.humidity);
    display.printf("Wind: %.1f m/s\n", w.windSpeed);
    display.printf("Sun:  %s ~ %s\n", w.sunrise.c_str(), w.sunset.c_str());
  }
  display.display();

  delay(50);
}










