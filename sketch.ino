
#include <Arduino.h>
#include <Wire.h>
#include <DHT.h>
#include <Adafruit_BMP085.h>

// ---------- SENSOR PINS ----------
#define DHT_PIN       15
#define DHT_TYPE      DHT22

#define SOIL_PIN      34
#define LDR_PIN       35
#define RAIN_PIN      32

#define TRIG_PIN      5
#define ECHO_PIN      18

// ---------- OUTPUT PINS ----------
#define PUMP_LED      26
#define BUZZER_PIN    27

// ---------- OBJECTS ----------
DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_BMP085 bmp;

// ---------- SETTINGS ----------
const float TANK_DEPTH_CM = 100.0;
const int SOIL_DRY_RAW = 4095;
const int SOIL_WET_RAW = 0;
const int RAIN_THRESHOLD = 1800;

bool bmpReady = false;
bool pumpState = false;

// ---------- READ ULTRASONIC ----------
float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(PUMP_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(PUMP_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();

  Wire.begin(21, 22);
  bmpReady = bmp.begin();

  Serial.println();
  Serial.println("PRECISION AGRICULTURE SYSTEM");
  Serial.println("----------------------------");

  if (bmpReady) {
    Serial.println("BMP180: Connected");
  } else {
    Serial.println("BMP180: Not detected");
  }
}

// ---------- MAIN LOOP ----------
void loop() {

  // 1. DHT22
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  // 2. SOIL MOISTURE SIMULATION
  int soilRaw = analogRead(SOIL_PIN);

  int soilMoisture = map(
    soilRaw,
    SOIL_DRY_RAW,
    SOIL_WET_RAW,
    0,
    100
  );

  soilMoisture = constrain(soilMoisture, 0, 100);

  // 3. LDR
  int lightRaw = analogRead(LDR_PIN);

  // 4. RAIN SIMULATION
  int rainRaw = analogRead(RAIN_PIN);
  bool rainDetected = (rainRaw < RAIN_THRESHOLD);

  // 5. BMP180
  float pressure = -1;

  if (bmpReady) {
    pressure = bmp.readPressure() / 100.0;
  }

  // 6. ULTRASONIC TANK LEVEL
  float distance = readDistance();
  float tankLevel = -1;

  if (distance >= 0 && distance <= TANK_DEPTH_CM) {
    tankLevel =
      ((TANK_DEPTH_CM - distance) / TANK_DEPTH_CM) * 100.0;
  }

  // 7. IRRIGATION DECISION
  bool validTank = tankLevel >= 0;

  if (soilMoisture < 30 &&
      !rainDetected &&
      validTank &&
      tankLevel > 20) {
    pumpState = true;
  }

  if (soilMoisture > 60 ||
      rainDetected ||
      !validTank ||
      tankLevel <= 20) {
    pumpState = false;
  }

  // 8. CONTROL OUTPUTS
  digitalWrite(PUMP_LED, pumpState ? HIGH : LOW);

  bool lowTank = !validTank || tankLevel <= 20;
  digitalWrite(BUZZER_PIN, lowTank ? HIGH : LOW);

  // 9. SERIAL MONITOR
  Serial.println("\n===== FARM MONITORING =====");

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT22: Reading error");
  } else {
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");
  }

  Serial.print("Soil Moisture: ");
  Serial.print(soilMoisture);
  Serial.println(" %");

  Serial.print("Light Sensor Raw: ");
  Serial.println(lightRaw);

  Serial.print("Rain Raw: ");
  Serial.println(rainRaw);

  Serial.print("Rain Status: ");
  Serial.println(rainDetected ? "RAIN DETECTED" : "NO RAIN");

  if (pressure >= 0) {
    Serial.print("Pressure: ");
    Serial.print(pressure);
    Serial.println(" hPa");
  } else {
    Serial.println("Pressure: BMP180 unavailable");
  }

  Serial.print("Tank Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  Serial.print("Tank Level: ");
  if (validTank) {
    Serial.print(tankLevel);
    Serial.println(" %");
  } else {
    Serial.println("Invalid reading");
  }

  Serial.print("Pump: ");
  Serial.println(pumpState ? "ON" : "OFF");

  Serial.print("Buzzer: ");
  Serial.println(lowTank ? "ON - LOW TANK ALERT" : "OFF");

  Serial.println("===========================");

  delay(2000);
}
