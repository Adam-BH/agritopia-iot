#include <WiFi.h>
#include <ESP32Servo.h>
#include "time.h"
#include <WebServer.h>

Servo myservo;
int servoPin = 18;

// --- WiFi credentials ---
const char* ssid     = "YOUR_WIFI";
const char* password = "YOUR_PASSWORD";

// Tunisia timezone
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 3600;
const int daylightOffset_sec = 0;

// ---- Scheduled Times ----
int scheduleMinutes[3] = {
  8 * 60 + 0,   // 08:00
  14 * 60 + 0,  // 14:00
  20 * 60 + 0   // 20:00
};

bool hasRun[3] = {false, false, false};

// Control from Flutter
bool servoEnabled = true;

// Web server for app control
WebServer server(80);

void moveServo() {
  if (!servoEnabled) {
    Serial.println("Servo is disabled. Movement canceled.");
    return;
  }
  Serial.println("Moving servo...");
  myservo.write(180);
  delay(60000);
  myservo.write(0);
  Serial.println("Servo done.");
}

void handleStop() {
  servoEnabled = false;
  myservo.write(0);
  server.send(200, "text/plain", "Servo stopped and disabled.");
  Serial.println("STOP received → Servo disabled & returned to 0°.");
}

void handleReset() {
  servoEnabled = true;
  for (int i = 0; i < 3; i++) hasRun[i] = false;
  server.send(200, "text/plain", "Servo reset and schedule re-enabled.");
  Serial.println("RESET received → Servo enabled again.");
}

void setup() {
  Serial.begin(115200);

  myservo.attach(servoPin, 500, 2400);
  myservo.write(0);

  // WiFi connection
  Serial.print("Connecting to WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println("\nWiFi connected!");
  Serial.println(WiFi.localIP());

  // Set up NTP Real Time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // Register endpoints
  server.on("/stop", HTTP_GET, handleStop);
  server.on("/reset", HTTP_GET, handleReset);

  server.begin();
  Serial.println("Server started!");
}

void loop() {
  server.handleClient();

  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    delay(2000);
    return;
  }

  int hour = timeinfo.tm_hour;
  int minute = timeinfo.tm_min;
  int totalMinutes = hour * 60 + minute;

  Serial.printf("Time: %02d:%02d | ServoEnabled: %d\n", hour, minute, servoEnabled);

  if (servoEnabled) {
    for (int i = 0; i < 3; i++) {
      if (totalMinutes == scheduleMinutes[i] && !hasRun[i]) {
        moveServo();
        hasRun[i] = true;
      }
    }
  }

  // Reset schedule daily at midnight
  if (hour == 0 && minute == 0) {
    for (int i = 0; i < 3; i++) hasRun[i] = false;
  }

  delay(1000);
}
