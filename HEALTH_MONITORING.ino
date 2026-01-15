#define BLYNK_TEMPLATE_ID "TMPL3KjBCEbpD"
#define BLYNK_TEMPLATE_NAME "HEALTH MONITORING"
#define BLYNK_AUTH_TOKEN "tGpOXMF9PXAl_0d9YajfY2G9qsibh3-Z"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include "MAX30100_PulseOximeter.h"
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>

// WiFi credentials
char ssid[] = "Maria";
char pass[] = "12345678";

// -------------------- MAX30100 --------------------
PulseOximeter pox;
uint32_t tsLastReport = 0;
#define REPORTING_PERIOD_MS 1000

// -------------------- DS18B20 --------------------
#define ONE_WIRE_BUS 18        // GPIO 18
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature bodyTempSensor(&oneWire);

// -------------------- DHT11 --------------------
#define DHTPIN 16              // GPIO 16
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// -------------------- Blynk Timer --------------------
BlynkTimer timer;

// Beat detected callback
void onBeatDetected() {
  Serial.println("Beat detected");
}

// Read DS18B20 & DHT11
void readOtherSensors() {

  // DS18B20 – Body temperature
  bodyTempSensor.requestTemperatures();
  float tempC = bodyTempSensor.getTempCByIndex(0);

  if (tempC != DEVICE_DISCONNECTED_C) {
    float tempF = tempC * 1.8 + 32.0;
    Serial.print("Body Temp (F): ");
    Serial.println(tempF);
    Blynk.virtualWrite(V2, tempF);
  } else {
    Serial.println("DS18B20 not detected");
  }

  // DHT11 – Room temperature
  float roomTemp = dht.readTemperature();
  if (!isnan(roomTemp)) {
    Serial.print("Room Temp (C): ");
    Serial.println(roomTemp);
    Blynk.virtualWrite(V3, roomTemp);
  } else {
    Serial.println("DHT11 read failed");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // I2C for MAX30100
  Wire.begin(21, 22);

  // Start Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Start sensors
  dht.begin();
  bodyTempSensor.begin();

  // Start MAX30100
  if (!pox.begin()) {
    Serial.println("MAX30100 FAILED");
    while (1);
  }
  Serial.println("MAX30100 READY");

  pox.setIRLedCurrent(MAX30100_LED_CURR_24MA);
  pox.setOnBeatDetectedCallback(onBeatDetected);

  // Read temp sensors every 3 seconds
  timer.setInterval(3000L, readOtherSensors);
}

void loop() {
  Blynk.run();
  timer.run();
  pox.update();

  if (millis() - tsLastReport > REPORTING_PERIOD_MS) {
    tsLastReport = millis();

    float hr = pox.getHeartRate();
    float spo2 = pox.getSpO2();

    Serial.print("HR: ");
    Serial.print(hr);
    Serial.print(" bpm | SpO2: ");
    Serial.print(spo2);
    Serial.println(" %");

    Blynk.virtualWrite(V0, hr);
    Blynk.virtualWrite(V1, spo2);
  }
}