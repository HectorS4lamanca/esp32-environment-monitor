// Classic ESP32-WROOM-32: DHT11, digital LDR, capacitive touch and I2C OLED.
// Power the three modules from verified 3V3/GND pairs on the breakout.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

constexpr uint8_t DHT_PIN = 4;     // DHT11 OUT (white wire)
constexpr uint8_t LDR_PIN = 34;    // LDR DO
constexpr uint8_t TOUCH_PIN = 27;  // Bare metal tip
constexpr uint8_t OLED_SDA = 21;
constexpr uint8_t OLED_SCL = 22;
constexpr uint8_t OLED_HEIGHT = 64; // Set to 32 for a 128x32 SSD1306.
constexpr int LDR_DARK_LEVEL = HIGH; // Set to LOW if covering the LDR gives LOW.

// Touch thresholds are percentages of the untouched startup reading.
constexpr uint8_t TOUCH_PRESS_PERCENT = 75;
constexpr uint8_t TOUCH_RELEASE_PERCENT = 85;
constexpr uint32_t DEBOUNCE_MS = 50;

DHT dht(DHT_PIN, DHT11);
Adafruit_SSD1306 oled(128, OLED_HEIGHT, &Wire, -1);
bool oledReady = false;
float temperatureC = NAN;
float humidity = NAN;
uint32_t touchBaseline = 0;
bool touched = false;         // Debounced state
bool pendingTouch = false;    // State observed at the sensor
uint32_t pendingSince = 0;
uint8_t page = 1;
uint32_t lastDisplay = 0;
uint32_t lastDhtRead = 0;
uint32_t lastSerialPrint = 0;

bool startDisplay() {
  if (!Wire.begin(OLED_SDA, OLED_SCL)) return false;
  for (uint8_t address = 0x3C; address <= 0x3D; ++address) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() != 0) continue;
    if (!oled.begin(SSD1306_SWITCHCAPVCC, address, false, false)) continue;
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setTextWrap(false);
    oled.setCursor(0, 0);
    oled.println("Keep touch wire free");
    oled.println("Calibrating...");
    oled.display();
    return true;
  }
  return false;
}

void printClimate(Print &out) {
  out.print("Temp:  ");
  if (isnan(temperatureC)) {
    out.println("No DHT reading");
  } else {
    out.print(temperatureC, 1);
    out.println(" C");
  }
  out.print("Humidity: ");
  if (isnan(humidity)) {
    out.println("--");
  } else {
    out.print(humidity, 1);
    out.println(" %");
  }
}

void printLightAndTouch(Print &out, int lightLevel) {
  out.print("Light: ");
  out.println(lightLevel == LDR_DARK_LEVEL ? "Dark" : "Bright");
  out.print("Touch: ");
  out.println(touched ? "Touched" : "Released");
}

void updateTouch(uint32_t value, uint32_t now) {
  // Require a continuous run past the active threshold before accepting an edge.
  const bool observed = touched
      ? value * 100 <= touchBaseline * TOUCH_RELEASE_PERCENT
      : value * 100 < touchBaseline * TOUCH_PRESS_PERCENT;

  if (observed != pendingTouch) {
    pendingTouch = observed;
    pendingSince = now;
  }
  if (pendingTouch != touched && now - pendingSince >= DEBOUNCE_MS) {
    touched = pendingTouch;
    if (!touched) {
      page = (page == 1) ? 2 : 1;  // Only an accepted release changes the page.
    }
  }
}

void drawPage(int lightLevel) {
  oled.clearDisplay();
  oled.setCursor(0, 0);
  if (page == 1) {
   oled.println("1/2  Climate");
    printClimate(oled);
  } else {
    oled.println("2/2  Light & touch");
    printLightAndTouch(oled, lightLevel);
  }
  if (OLED_HEIGHT >= 64) oled.setCursor(0, OLED_HEIGHT - 8);
  oled.println(touched ? "Release for next page" : "Touch for next page");
  oled.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(LDR_PIN, INPUT);
  dht.begin();
  Serial.println("Keep the GPIO27 touch wire untouched for 2 seconds.");
  oledReady = startDisplay();
  if (!oledReady) Serial.println("OLED unavailable. Using Serial Monitor.");
  uint32_t sum = 0;
  for (int i = 0; i < 40; ++i) {
    sum += touchRead(TOUCH_PIN);
    delay(50);
  }
  touchBaseline = sum / 40;
  Serial.print("Untouched baseline: ");
  Serial.println(touchBaseline);
}

void loop() {
  const uint32_t now = millis();
  if (now - lastDhtRead >= 2000) {
    lastDhtRead = now;
    humidity = dht.readHumidity();
    temperatureC = dht.readTemperature();
  }

  const int lightLevel = digitalRead(LDR_PIN);
  const uint32_t touchValue = touchRead(TOUCH_PIN);
  updateTouch(touchValue, now);

  if (oledReady && now - lastDisplay >= 100) {
    lastDisplay = now;
    drawPage(lightLevel);
  }
  if (now - lastSerialPrint >= 1000) {
    lastSerialPrint = now;
    Serial.print("Page: ");
    Serial.println(page);
    printClimate(Serial);
    printLightAndTouch(Serial, lightLevel);
    Serial.print("LDR DO=");
    Serial.print(lightLevel == HIGH ? "HIGH" : "LOW");
    Serial.print("  Touch raw=");
    Serial.println(touchValue);
    Serial.println();
  }
  delay(5);
}