#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <WiFi.h>
#include <WebServer.h>

// WiFi
const char* ssid = "YOUR_WIFI";
const char* password = "YOUR_PASSWORD";

WebServer server(80);

// SENSOR PINS
#define DHTPIN 15
#define DHTTYPE DHT22

#define ONE_WIRE_BUS 4

#define PH_PIN 34
#define EC_PIN 35
#define DO_PIN 32
#define ACS_PIN 33
#define LEVEL_PIN 25

DHT dht(DHTPIN, DHTTYPE);
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Calibration
float ph_offset = 0.0;
float ec_factor = 1.0;

float sensitivity = 0.185;
float offsetVoltage = 2.5;

// Thresholds
float MIN_WATER_TEMP = 22.0;
float MAX_WATER_TEMP = 30.0;

float MIN_PH = 6.5;
float MAX_PH = 8.0;

float MIN_DO = 4.0;
float MAX_CURRENT = 2.0;

// Last readings
float airTemp, airHum;
float waterTemp;
float phValue, ecValue, doValue;
float currentValue;
String waterLevel;

// Timing
unsigned long previousRead = 0;
const unsigned long readInterval = 1000; // 1 second

//SENSOR FUNCTIONS
float readPH() {
  float v = analogRead(PH_PIN) * (3.3 / 4095.0);
  return (v * 3.5) + ph_offset;
}

float readEC() {
  float v = analogRead(EC_PIN) * (3.3 / 4095.0);
  return v * 1000 * ec_factor;
}

float readDO() {
  float v = analogRead(DO_PIN) * (3.3 / 4095.0);
  return v * 5.0;
}

float readCurrent() {
  float v = analogRead(ACS_PIN) * (3.3 / 4095.0);
  return (v - offsetVoltage) / sensitivity;
}

String readWaterLevel() {
  return digitalRead(LEVEL_PIN) == LOW ? "LOW" : "OK";
}

//ALERT FUNCTION 
void sendAlert(String msg) {
  Serial.print("⚠ ALERT: ");
  Serial.println(msg);
}

//API ENDPOINT
void handleRealtime() {
  String json = "{";
  json += "\"airTemp\":" + String(airTemp) + ",";
  json += "\"airHumidity\":" + String(airHum) + ",";
  json += "\"waterTemp\":" + String(waterTemp) + ",";
  json += "\"pH\":" + String(phValue) + ",";
  json += "\"EC\":" + String(ecValue) + ",";
  json += "\"DO\":" + String(doValue) + ",";
  json += "\"current\":" + String(currentValue) + ",";
  json += "\"waterLevel\":\"" + waterLevel + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

//SETUP
void setup() {
  Serial.begin(115200);
  dht.begin();
  sensors.begin();
  pinMode(LEVEL_PIN, INPUT_PULLUP);

  // WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  // API
  server.on("/realtime", handleRealtime);
  server.begin();
}

//LOOP
void loop() {
  server.handleClient();
  unsigned long now = millis();

  // Read sensors every 1 second
  if (now - previousRead >= readInterval) {
    previousRead = now;

    airTemp = dht.readTemperature();
    airHum = dht.readHumidity();

    sensors.requestTemperatures();
    waterTemp = sensors.getTempCByIndex(0);

    phValue = readPH();
    ecValue = readEC();
    doValue = readDO();
    currentValue = readCurrent();
    waterLevel = readWaterLevel();

    // Alerts
    if (waterTemp < MIN_WATER_TEMP) sendAlert("Water temperature TOO LOW!");
    if (waterTemp > MAX_WATER_TEMP) sendAlert("Water temperature TOO HIGH!");
    if (phValue < MIN_PH) sendAlert("pH TOO ACIDIC!");
    if (phValue > MAX_PH) sendAlert("pH TOO BASIC!");
    if (doValue < MIN_DO) sendAlert("Dissolved Oxygen TOO LOW!");
    if (currentValue > MAX_CURRENT) sendAlert("Current HIGH! Pump issue!");
    if (waterLevel == "LOW") sendAlert("Water level LOW!");
  }
}
