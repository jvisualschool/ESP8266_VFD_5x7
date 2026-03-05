# 📟 LGL VFD STUDIO Dual Display System (ESP8266)

이 프로젝트는 **ESP8266 (NodeMCU v2)**를 기반으로 **VFD (Vacuum Fluorescent Display)**와 **OLED (SSD1306)**를 동시에 제어하여 시계, 서울 기상 정보, 그리고 시스템 상태를 미려하게 표시하는 오픈소스 임베디드 프로젝트입니다.

---

## 🚀 주요 기능 (Features)

1.  **Dual Display Integration**:
    *   **VFD**: 영화 같은 텍스트 전환 효과 (Fade In/Out, Scrolling Intro).
    *   **OLED**: 128x64 해상도를 활용한 종합 시스템/기상 정보 상황판.
2.  **Smart Information Display**:
    *   **카운트다운 부팅**: 시스템 안정화를 위한 10초 카운트다운.
    *   **실시간 서울 날씨**: OpenWeatherMap API를 통해 온도, 습도, 기압, 풍속, 일출/일몰 정보를 10분마다 업데이트.
    *   **네트워크 시간 (NTP)**: 인터넷 연결을 통한 정확한 시간 동기화 (KST: UTC+9).
    *   **상세 시스템 모니터링**: MPU 정보, Free Heap 메모리, WiFi 신호 세기(RSSI), 업타임 추적.
3.  **Advanced VFD Control Logic**:
    *   **로직 레벨 보정**: 3.3V 신호를 5V VFD가 인식할 수 있도록 정밀한 타이밍 딜레이 적용.
    *   **페이드 효과**: 밝기 제어(Brightness Control)를 통한 부드러운 화면 전환.

---

## 🛠 하드웨어 구성 (Hardware)

### 1. 주요 부품
*   **MCU**: ESP8266 (NodeMCU v2)
*   **VFD Display**: LGL VFD STUDIO (16x1, 5x7 Dot Matrix)
*   **OLED Display**: 0.96" SSD1306 (128x64, I2C)
*   **Power**: 빵보드용 5V 전원 모듈 (MB102 등 외부 전원 권장)

### 2. 핀 맵 (Pin Mapping)

| VFD (5핀) | ESP8266 Pin | 역할 |
| :-- | :-- | :-- |
| **VCC** | **Breadboard 5V** | 외부 전원 (5V) |
| **GND** | **Common GND** | **GND 통일 필수** |
| **CS** | **D7 (GPIO13)** | Chip Select |
| **CLK** | **D1 (GPIO5)** | Serial Clock |
| **SDI** | **D2 (GPIO4)** | Serial Data Input |

| OLED (I2C) | ESP8266 Pin | 역할 |
| :-- | :-- | :-- |
| **VCC** | **3.3V** | ESP8266 내장 전원 |
| **GND** | **GND** | 그라운드 |
| **SDA** | **D5 (GPIO14)** | I2C Data |
| **SCL** | **D6 (GPIO12)** | I2C Clock |

---

## 📦 의존성 라이브러리 (Dependencies)

아래 라이브러리가 설치되어 있어야 합니다:
*   `Adafruit_GFX` (OLED 그래픽 엔진)
*   `Adafruit_SSD1306` (OLED 드라이버)
*   `ArduinoJson` (날씨 데이터 파싱)
*   `NTPClient` (서버 시간 동기화)
*   `ESP8266WiFi` / `ESP8266HTTPClient` (내장)

---

## ⌨️ 빌드 및 업로드 (Build & Upload)

`arduino-cli`를 사용하여 명령행에서 바로 빌드하고 업로드할 수 있습니다.

```bash
# 컴파일 및 업로드 통합 명령
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 ESP8266_VFD_5x7.ino && \
arduino-cli upload -p /dev/cu.usbserial-10 --fqbn esp8266:esp8266:nodemcuv2 ESP8266_VFD_5x7.ino

# 시리얼 모니터 확인
arduino-cli monitor -p /dev/cu.usbserial-10 --config baudrate=115200
```

---

## ⚠️ 개발자 노트 (Developer Notes)

1.  **전력 및 로직 레벨**: 
    VFD를 5V로 구동할 때 ESP8266의 3.3V 신호가 인식되지 않는 경우가 있습니다. 이 코드는 `delayMicroseconds(50)`와 같은 긴 지연 시간을 통해 신호 안정성을 확보했습니다. 화면이 나오지 않는다면 이 딜레이 값을 조절하십시오.
2.  **Wi-Fi 설정**: 
    코드 상단의 `ssid`와 `password`를 본인의 환경에 맞게 수정해야 합니다. 2.4GHz Wi-Fi만 지원합니다.
3.  **API Key**: 
    OpenWeatherMap API Key가 유효한지 확인하십시오. 현재 서울(Seoul, KR)로 고정되어 있습니다.
4.  **페이드-인 효과**: 
    VFD의 `ET6302` 계열 컨트롤러는 밝기 설정을 지원합니다. 이 프로젝트에서는 루프 전환마다 밝기를 재발생시켜 고휘도를 유지하도록 설계되었습니다.

---

**Developed by Antigravity AI for LGL Studio.**
