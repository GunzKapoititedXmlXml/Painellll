#include <ESP8266WiFi.h>
#include <lwip/napt.h>
#include <lwip/dns.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define STASSID "REYHAN HOTSPOT BONTOT"
#define STAPSK  ""

#define AP_NAME "gunz"
#define AP_PASS "gunzxyz123"

#define STATUS_LED LED_BUILTIN

#define NAPT 1000
#define NAPT_PORT 10

bool apStarted = false;
bool naptEnabled = false;
bool ledBlinkState = false;
unsigned long lastLEDBlink = 0;
unsigned long ledInterval = 500;
unsigned long lastUIUpdate = 0;
unsigned long lastReconnectAttempt = 0;
uint32_t rngState = 123456789;

uint32_t fastRand() {
  rngState ^= rngState << 13;
  rngState ^= rngState >> 17;
  rngState ^= rngState << 5;
  return rngState;
}

void setLED(bool on) {
  digitalWrite(STATUS_LED, on ? LOW : HIGH);
}

void updateLED() {
  if (millis() - lastLEDBlink < ledInterval) return;
  lastLEDBlink = millis();
  ledBlinkState = !ledBlinkState;

  if (WiFi.status() != WL_CONNECTED) {
    ledInterval = 500;
    setLED(ledBlinkState);
    return;
  }

  ledInterval = 60 + (fastRand() % 160);
  setLED(ledBlinkState);
}

void setup() {
  pinMode(0, INPUT_PULLUP);
  pinMode(STATUS_LED, OUTPUT);
  setLED(false);

  Wire.begin();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.drawRect(0, 0, 128, 64, WHITE);
  display.setCursor(20, 10);
  display.print("Booting...");
  display.display();

  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setAutoConnect(true);
  WiFi.setOutputPower(20.5);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.setPhyMode(WIFI_PHY_MODE_11N);
  WiFi.setChannel(1, WIFI_AP_STA);
  WiFi.hostname("gunz-extender");
  WiFi.mode(WIFI_STA);
  WiFi.begin(STASSID, STAPSK);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 30000) {
    updateLED();
    display.clearDisplay();
    display.drawRect(0, 0, 128, 64, WHITE);
    display.setCursor(10, 10);
    display.print("Connecting WiFi...");
    display.setCursor(10, 30);
    display.print(STASSID);
    display.setCursor(10, 45);
    display.print((millis() - startAttempt) / 1000);
    display.print("s");
    display.display();
    delay(50);
  }

  IPAddress dns1 = WiFi.dnsIP(0);
  IPAddress dns2 = WiFi.dnsIP(1);
  if (dns1 == IPAddress(0, 0, 0, 0)) dns1 = IPAddress(8, 8, 8, 8);
  if (dns2 == IPAddress(0, 0, 0, 0)) dns2 = IPAddress(1, 1, 1, 1);

  WiFi.softAPConfig(
    IPAddress(172, 217, 28, 254),
    IPAddress(172, 217, 28, 254),
    IPAddress(255, 255, 255, 0)
  );

  auto& server = WiFi.softAPDhcpServer();
  server.setDns(dns1);

  if (WiFi.softAP(AP_NAME, AP_PASS)) {
    apStarted = true;
  } else {
    apStarted = false;
  }

  WiFi.setOutputPower(20.5);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);

  int rc = ip_napt_init(NAPT, NAPT_PORT);
  if (rc == 0) {
    ip_napt_enable_no(SOFTAP_IF, 1);
    naptEnabled = true;
  } else {
    naptEnabled = false;
  }
}

void updateUI() {
  display.clearDisplay();
  display.drawRect(0, 0, 128, 64, WHITE);
  static bool isInverted = false;

  if (WiFi.status() != WL_CONNECTED) {
    display.setCursor(15, 25);
    display.print("Connection Lost!");
    display.setCursor(15, 40);
    display.print("Reconnecting...");
    isInverted = !isInverted;
    display.invertDisplay(isInverted);
  } else {
    display.invertDisplay(false);

    long rssi = WiFi.RSSI();
    int strength = constrain(map(rssi, -100, -30, 0, 100), 0, 100);
    int clients = WiFi.softAPgetStationNum();

    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(25, 5);
    display.print("WIFI EXTENDER");
    display.drawLine(0, 15, 128, 15, WHITE);

    display.setCursor(5, 20);
    display.print("SSID: ");
    display.print(STASSID);

    display.drawRect(10, 32, 102, 10, WHITE);
    display.fillRect(11, 33, strength, 8, WHITE);

    display.setCursor(5, 48);
    display.print("Users: ");
    display.print(clients);
    display.print("  Signal: ");
    display.print(strength);
    display.print("%");
  }
  display.display();
}

void loop() {
  if (digitalRead(0) == LOW) {
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
    display.clearDisplay();
    display.setCursor(20, 20);
    display.print("Resetting...");
    display.display();
    delay(500);
  }

  if (WiFi.status() != WL_CONNECTED && millis() - lastReconnectAttempt > 5000) {
    lastReconnectAttempt = millis();
    WiFi.disconnect();
    WiFi.begin(STASSID, STAPSK);
  }

  updateLED();

  if (millis() - lastUIUpdate >= 1000) {
    lastUIUpdate = millis();
    updateUI();
  }
}
