#include <WiFi.h>
#include <ESP32Servo.h>
#include <math.h>
#include <time.h>

// -------------------------
// Servo pins
// -------------------------
#define HORIZ_PIN 17
#define VERT_PIN 19

Servo horizServo;
Servo vertServo;

const int MIN_PW = 500;
const int MAX_PW = 2500;

// -------------------------
// WiFi + Time (Tunisia)
// -------------------------
const char* ssid = "Teb's iPhone";
const char* password = "kakapipi24";

const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 3600;   // Tunisia = GMT+1
const int daylightOffset_sec = 0;

// -------------------------
// Tunisia coordinates
// -------------------------
double latitude = 36.8065;
double longitude = 10.1815;

// -------------------------
// Convert angle 0–180 → pulse width
// -------------------------
int angleToPulse(int angle) {
  angle = constrain(angle, 0, 180);
  return MIN_PW + (MAX_PW - MIN_PW) * (angle / 180.0);
}

// -------------------------
// Move servo to angle
// -------------------------
void moveServo(Servo &servo, int angle) {
  int pulse = angleToPulse(angle);
  servo.write(angle);
  delay(350);
}

// -------------------------
// Sun position algorithm
// Based on NOAA solar calculations
// -------------------------
void getSunPosition(double lat, double lon, int year, int month, int day, int hour, int minute, double &az, double &el) {
  
  double rad = M_PI / 180.0;
  double deg = 180.0 / M_PI;

  // Convert time to Julian date
  int A = floor((14 - month) / 12);
  int Y = year + 4800 - A;
  int M = month + 12 * A - 3;

  double JDN = day + floor((153 * M + 2) / 5) + 365 * Y + floor(Y / 4) - floor(Y / 100) + floor(Y / 400) - 32045;
  double JD = JDN + (hour - 12) / 24.0 + minute / 1440.0;

  double n = JD - 2451545.0;

  // Mean longitude
  double L = fmod(280.46 + 0.9856474 * n, 360.0);

  // Mean anomaly
  double g = fmod(357.528 + 0.9856003 * n, 360.0) * rad;

  // Ecliptic longitude
  double lambda = (L + 1.915 * sin(g) + 0.020 * sin(2 * g)) * rad;

  // Obliquity of the ecliptic
  double epsilon = (23.439 - 0.0000004 * n) * rad;

  // Right ascension
  double alpha = atan2(cos(epsilon) * sin(lambda), cos(lambda));

  // Declination
  double delta = asin(sin(epsilon) * sin(lambda));

  // Local sidereal time
  double J2000 = JD - 2451545.0;
  double LST = fmod(280.46061837 + 360.98564736629 * J2000 + lon, 360.0) * rad;

  // Hour angle
  double H = LST - alpha;

  // Elevation
  el = asin(sin(lat * rad) * sin(delta) + cos(lat * rad) * cos(delta) * cos(H)) * deg;

  // Azimuth
  az = atan2(-sin(H), tan(delta) * cos(lat * rad) - sin(lat * rad) * cos(H)) * deg;
  az = fmod(az + 360.0, 360.0);
}

// -------------------------
// Setup
// -------------------------
void setup() {
  Serial.begin(115200);

  horizServo.attach(HORIZ_PIN, MIN_PW, MAX_PW);
  vertServo.attach(VERT_PIN, MIN_PW, MAX_PW);

  horizServo.write(90);
  vertServo.write(45);

  Serial.println("Connecting to WiFi…");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  Serial.println("Time synced.");
}

// -------------------------
// Main loop
// -------------------------
void loop() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Failed to get time");
    delay(2000);
    return;
  }

  double az, el;
  getSunPosition(
      latitude,
      longitude,
      timeinfo.tm_year + 1900,
      timeinfo.tm_mon + 1,
      timeinfo.tm_mday,
      timeinfo.tm_hour,
      timeinfo.tm_min,
      az, el
  );

  Serial.printf("☀ Sun → Azimuth = %.2f° | Elevation = %.2f°\n", az, el);

  // Map angles to servo limits
  int horiz = constrain(az, 0, 180);
  int vert = constrain(el, 0, 90);

  moveServo(horizServo, horiz);
  moveServo(vertServo, vert);

  delay(60000);  // update every minute
}
