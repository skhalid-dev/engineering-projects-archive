// Solar tilt bench demonstration: ESP32-S3 + XGBoost + MPU6050 + MG995R.
// Put xgboost_model.h from esp32_ml_benchmark.zip beside this sketch.
// Synchronize Qatar time from the phone hotspot at startup; Serial time is a backup.
// Serial commands: h (home), f (inject/clear sensor fault), a 30 (manual 30 deg), m (return to ML).

#include <Arduino.h>
#include <Wire.h>
#include <BH1750.h>
#include <DHT.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include <sys/time.h>
#include <WiFi.h>
#include <math.h>
#include "xgboost_model.h"

// ---------------- Wiring and design settings ----------------
constexpr uint8_t LDR_PIN = 5, NTC_PIN = 4, DHT_PIN = 16, SERVO_PIN = 13;
constexpr uint8_t SDA_MAIN = 8, SCL_MAIN = 9; // BH1750
constexpr uint8_t SDA_OLED = 1, SCL_OLED = 2; // OLED stays on its own pins
constexpr uint8_t SDA_IMU = 14, SCL_IMU = 12; // MPU6050 on Wire1
constexpr uint8_t BH_ADDRESS = 0x23, OLED_ADDRESS = 0x3C;
const char WIFI_SSID[] = "Saifullah's Galaxy S10+";
const char WIFI_PASSWORD[] = "vgov0209";
constexpr float Vcc = 3.278f;
constexpr float LDR_FIXED_OHM = 251.0f, NTC_FIXED_OHM = 9840.0f;
constexpr float LDR_R10_OHM = 26042.0f, LDR_GAMMA = 0.665f;
constexpr float ADC_SLOPE = 0.994193f, ADC_INTERCEPT = 0.027195f;
constexpr float NTC_R25_OHM = 10000.0f, NTC_BETA_K = 3977.0f;
constexpr float ADC_MIN_V = 0.10f, ADC_MAX_V = 3.00f;
constexpr unsigned long IMU_PERIOD_MS = 10, SENSOR_PERIOD_MS = 500;
constexpr unsigned long DHT_PERIOD_MS = 2200, DECISION_PERIOD_MS = 10000;
constexpr unsigned long STALE_MS = 2500, TRIM_PERIOD_MS = 600;
constexpr float FILTER_ALPHA = 0.98f, ACC_TRUST_G = 0.15f;
constexpr float TRIM_GAIN = 0.65f, DEADBAND_DEG = 0.50f;
constexpr float LINKAGE_RATIO = 0.902f, SERVO_HOME_DEG = 86.0f;
constexpr float SERVO_MIN_DEG = 15.0f, SERVO_MAX_DEG = 86.0f;
constexpr float ACC_SCALE[3] = {1.004490f, 1.003365f, 0.975895f};
constexpr float ACC_OFFSET[3] = {-0.030895f, 0.005581f, 0.071424f};

TwoWire imuBus(1);
BH1750 lightMeter;
DHT dht(DHT_PIN, DHT22);
Adafruit_MPU6050 mpu;
Adafruit_SSD1306 display(128, 64, &Wire, -1);
bool oledReady = false, bhReady = false, imuReady = false;
bool injectFault = false, manualMode = false, clockSet = false;
float commandedServo = SERVO_HOME_DEG, targetDeg = 0, measuredDeg = 0;
float homeAngle = 0, gyroBias = 0, filteredAngle = 0;
unsigned long lastImuMs = 0, lastImuGoodMs = 0, lastTrimMs = 0, trimReadyMs = 0;
unsigned long lastSensorMs = 0, lastGoodSensorMs = 0, lastDhtMs = 0, lastGoodDhtMs = 0;
unsigned long lastDecisionMs = 0, lastDisplayMs = 0;

float luxWindow[10] = {}, luxSum = 0, lastLux = NAN;
uint8_t luxIndex = 0, luxCount = 0;
float ntcTemp = NAN, humidity = NAN, bhLux = NAN, rawLdrV = NAN, ldrV = NAN;
float tempFiveSecondsAgo = NAN, tempSlope = NAN;
unsigned long tempHistoryMs = 0;
unsigned long pendingLightChangeMs = 0;
const char *mode = "START";

// Wire is switched only between complete transactions. Wire1 keeps the IMU
// on its own independent hardware controller throughout.
bool selectMainBus(uint8_t sda, uint8_t scl) {
  Wire.end();
  bool ok = Wire.begin(sda, scl);
  if (ok) Wire.setClock(100000);
  return ok;
}

float wrap180(float x) {
  while (x > 180.0f) x -= 360.0f;
  while (x < -180.0f) x += 360.0f;
  return x;
}

void setServo(float deg) {
  commandedServo = constrain(deg, SERVO_MIN_DEG, SERVO_MAX_DEG);
  uint32_t pulseUs = 500 + (uint32_t)roundf(commandedServo * 2000.0f / 180.0f);
  ledcWrite(SERVO_PIN, (uint32_t)((pulseUs / 20000.0f) * 16383.0f));
}

void commandPanel(float angle) {
  targetDeg = constrain(angle, 0.0f, 60.0f);
  setServo(SERVO_HOME_DEG - targetDeg / LINKAGE_RATIO);
  lastTrimMs = millis();
  trimReadyMs = lastTrimMs + 1400; // initial slew, then 600 ms between trims
}

bool readImu(float a[3], float &rateY) {
  imuBus.beginTransmission(0x68);
  if (imuBus.endTransmission() != 0) return false;

  sensors_event_t acc, gyr, temp;
  if (!mpu.getEvent(&acc, &gyr, &temp)) return false;
  const float v[3] = {acc.acceleration.x, acc.acceleration.y, acc.acceleration.z};
  for (int i = 0; i < 3; i++) a[i] = v[i] / 9.80665f * ACC_SCALE[i] + ACC_OFFSET[i];
  rateY = gyr.gyro.y * RAD_TO_DEG;
  return true;
}

bool homePanel() {
  manualMode = false;
  setServo(SERVO_HOME_DEG);
  targetDeg = 0;
  delay(2500); // panel must be stationary at the mechanical zero
  double ax = 0, az = 0, gy = 0;
  int valid = 0;
  for (int i = 0; i < 200; i++) {
    float a[3], rate;
    if (readImu(a, rate)) { ax += a[0]; az += a[2]; gy += rate; valid++; }
    delay(10);
  }
  imuReady = valid >= 150;
  if (!imuReady) { Serial.println("# HOMING FAILED: insufficient MPU6050 samples"); return false; }
  homeAngle = atan2f((float)az, (float)ax) * RAD_TO_DEG;
  gyroBias = gy / valid;
  filteredAngle = measuredDeg = 0;
  lastImuMs = lastImuGoodMs = millis();
  Serial.printf("# HOME: %d samples; Y gyro bias %.3f deg/s\n", valid, gyroBias);
  return true;
}

void updateImu(unsigned long now) {
  if (now - lastImuMs < IMU_PERIOD_MS || !imuReady) return;
  float dt = (now - lastImuMs) / 1000.0f;
  lastImuMs = now;
  float a[3], rateY;
  if (!readImu(a, rateY)) {
    imuBus.begin(SDA_IMU, SCL_IMU);
    imuBus.setClock(100000);
    imuBus.setTimeOut(50);
    return;
  }
  lastImuGoodMs = now;
  float accelAngle = wrap180(atan2f(a[2], a[0]) * RAD_TO_DEG - homeAngle);
  float magnitude = sqrtf(a[0]*a[0] + a[1]*a[1] + a[2]*a[2]);
  filteredAngle += -(rateY - gyroBias) * dt;
  if (fabsf(magnitude - 1.0f) < ACC_TRUST_G)
    filteredAngle += (1.0f - FILTER_ALPHA) * wrap180(accelAngle - filteredAngle);
  filteredAngle = wrap180(filteredAngle);
  measuredDeg = -filteredAngle;
}

float adcVoltage(uint8_t pin) {
  uint32_t sum = 0;
  for (int i = 0; i < 32; i++) { sum += analogRead(pin); delayMicroseconds(200); }
  return (sum / (32.0f * 4095.0f)) * Vcc;
}

void updateSensors(unsigned long now) {
  if (now - lastSensorMs < SENSOR_PERIOD_MS) return;
  lastSensorMs = now;
  rawLdrV = adcVoltage(LDR_PIN);
  ldrV = ADC_SLOPE * rawLdrV + ADC_INTERCEPT;
  float ntcV = adcVoltage(NTC_PIN);
  bool validLdr = isfinite(ldrV) && ldrV >= ADC_MIN_V && ldrV <= ADC_MAX_V;
  bool validNtc = isfinite(ntcV) && ntcV >= ADC_MIN_V && ntcV <= ADC_MAX_V;
  if (validLdr) {
    float resistance = LDR_FIXED_OHM * (Vcc / ldrV - 1.0f);
    lastLux = 10.0f * powf(LDR_R10_OHM / resistance, 1.0f / LDR_GAMMA);
    if (!isfinite(lastLux) || lastLux < 0 || lastLux > 200000.0f) validLdr = false;
  }
  if (validNtc) {
    float resistance = NTC_FIXED_OHM * ntcV / (Vcc - ntcV);
    float kelvin = 1.0f / (1.0f / 298.15f + logf(resistance / NTC_R25_OHM) / NTC_BETA_K);
    ntcTemp = kelvin - 273.15f;
    if (!isfinite(ntcTemp) || ntcTemp < -20 || ntcTemp > 100) validNtc = false;
  }
  if (validLdr && validNtc) {
    float oldMean = luxCount == 10 ? luxSum / 10.0f : NAN;
    if (luxCount == 10) luxSum -= luxWindow[luxIndex]; else luxCount++;
    luxWindow[luxIndex] = lastLux;
    luxSum += lastLux;
    luxIndex = (luxIndex + 1) % 10;
    if (!pendingLightChangeMs && isfinite(oldMean) &&
        fabsf(lastLux - oldMean) > fmaxf(50.0f, 0.20f * oldMean))
      pendingLightChangeMs = now;
    lastGoodSensorMs = now;
    if (isnan(tempFiveSecondsAgo)) { tempFiveSecondsAgo = ntcTemp; tempHistoryMs = now; }
    if (now - tempHistoryMs >= 5000) {
      tempSlope = (ntcTemp - tempFiveSecondsAgo) / ((now - tempHistoryMs) / 1000.0f);
      tempFiveSecondsAgo = ntcTemp;
      tempHistoryMs = now;
    }
  } else {
    lastGoodSensorMs = 0;
    luxCount = luxIndex = 0; luxSum = 0;
  }
  if (bhReady) {
    float reading = lightMeter.readLightLevel();
    bhLux = isfinite(reading) && reading >= 0 ? reading : NAN;
  }
}

void updateHumidity(unsigned long now) {
  if (now - lastDhtMs < DHT_PERIOD_MS) return;
  lastDhtMs = now;
  float h = dht.readHumidity();
  if (isfinite(h) && h >= 0 && h <= 100) { humidity = h; lastGoodDhtMs = now; }
  else lastGoodDhtMs = 0;
}

bool getClock(struct tm &local) {
  if (!clockSet) return false;
  time_t seconds = time(nullptr);
  return localtime_r(&seconds, &local) != nullptr && local.tm_year >= 126;
}

void syncClockFromHotspot() {
  Serial.println("# Connecting to hotspot for time synchronization...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) delay(100);
  if (WiFi.status() == WL_CONNECTED) {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    setenv("TZ", "AST-3", 1); tzset();
    struct tm local;
    if (getLocalTime(&local, 8000) && local.tm_year >= 126) {
      clockSet = true;
      Serial.println("# Qatar clock synchronized from NTP");
    } else Serial.println("# NTP unavailable; use Serial time command");
  } else Serial.println("# Hotspot unavailable; use Serial time command");
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

float scheduledAngle() {
  struct tm local;
  if (!getClock(local)) return 0;
  int minute = local.tm_hour * 60 + local.tm_min;
  if (minute < 5*60) return 60;
  if (minute < 9*60+20) return 0;
  if (minute < 13*60+40) return 20;
  if (minute < 18*60) return 40;
  return 60;
}

bool inputsValid(unsigned long now) {
  return !injectFault && imuReady && now - lastImuGoodMs < STALE_MS &&
         lastGoodSensorMs && now - lastGoodSensorMs < STALE_MS && luxCount == 10 &&
         lastGoodDhtMs && now - lastGoodDhtMs < 5000 && isfinite(tempSlope);
}

void runDecision(unsigned long now) {
  uint32_t started = micros();
  uint32_t inferenceUs = 0;
  int predictedClass = -1;
  float requested = scheduledAngle();
  struct tm local;
  mode = getClock(local) ? "FALLBACK" : "NO_CLOCK";
  if (manualMode) {
    requested = targetDeg;
    mode = "MANUAL";
  } else if (inputsValid(now)) {
    double in[5] = {luxSum / luxCount, ntcTemp, tempSlope, humidity,
                    (luxSum / luxCount) * ntcTemp / 1000.0};
    double scores[7] = {};
    uint32_t t0 = micros();
    predict_xgb(in, scores);
    inferenceUs = micros() - t0;
    bool valid = true;
    for (double score : scores) if (!isfinite(score)) valid = false;
    if (valid) {
      predictedClass = 0;
      for (int k = 1; k < 7; k++) if (scores[k] > scores[predictedClass]) predictedClass = k;
      requested = 10.0f * predictedClass;
      mode = "XGBOOST";
    }
  }
  if (!imuReady || now - lastImuGoodMs >= STALE_MS) {
    requested = 0; mode = "IMU_FAULT";
  }
  bool movedCommand = fabsf(requested - targetDeg) > 0.01f;
  if (movedCommand) commandPanel(requested);
  long observedToCommandMs = pendingLightChangeMs && movedCommand ?
                             (long)(millis()-pendingLightChangeMs) : -1;
  pendingLightChangeMs = 0;

  char stamp[24] = "CLOCK_UNSET";
  if (getClock(local)) strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &local);
  Serial.printf("%s,%lu,%s,%d,%.2f,%.2f,%.1f,%.1f,%.2f,%.2f,%.2f,%.2f,%.1f,%.1f,%.2f,%lu,%lu,%ld\n",
                stamp, now, mode, predictedClass, rawLdrV, ldrV,
                luxCount ? luxSum/luxCount : NAN, bhLux, ntcTemp, humidity, tempSlope,
                targetDeg, commandedServo, measuredDeg, targetDeg-measuredDeg,
                inferenceUs, micros()-started, observedToCommandMs);
  Serial.flush();
}

void trimServo(unsigned long now) {
  if (!imuReady || now - lastImuGoodMs >= STALE_MS ||
      (int32_t)(now-trimReadyMs) < 0 || now-lastTrimMs < TRIM_PERIOD_MS) return;
  lastTrimMs = now;
  float err = targetDeg - measuredDeg;
  if (fabsf(err) > DEADBAND_DEG)
    setServo(commandedServo - constrain(TRIM_GAIN * err, -3.0f, 3.0f));
}

void updateDisplay(unsigned long now) {
  if (!oledReady || now-lastDisplayMs < 1000) return;
  lastDisplayMs = now;
  display.clearDisplay(); display.setTextColor(SSD1306_WHITE); display.setTextSize(1);
  display.setCursor(0,0); display.print("T "); display.print(ntcTemp,1);
  display.print("C  H "); display.print(humidity,0); display.println("%");
  display.print("LDR "); if (luxCount) display.print(luxSum/luxCount,0); else display.print("--"); display.println(" lx");
  display.print("BH  "); display.print(bhLux,0); display.println(" lx");
  display.print("Target "); display.print(targetDeg,0); display.print("  Meas "); display.println(measuredDeg,1);
  display.print("Mode "); display.println(mode);
  struct tm local;
  if (getClock(local)) { char buf[22]; strftime(buf,sizeof(buf),"%d/%m %H:%M:%S",&local); display.println(buf); }
  else display.println("Set time via Serial");
  if (selectMainBus(SDA_OLED, SCL_OLED)) {
    display.display();
  } else {
    oledReady = false;
    Serial.println("# WARNING: OLED I2C bus switched failed; display disabled");
  }
  if (!selectMainBus(SDA_MAIN, SCL_MAIN)) bhReady = false;
}

void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n'); line.trim();
  if (line.equalsIgnoreCase("h")) { homePanel(); commandPanel(0); return; }
  if (line.equalsIgnoreCase("f")) { injectFault = !injectFault; Serial.printf("# injected_fault=%d\n",injectFault); return; }
  if (line.equalsIgnoreCase("m")) { manualMode = false; Serial.println("# ML mode"); return; }
  if (line.startsWith("a ")) {
    float a = line.substring(2).toFloat();
    if (a >= 0 && a <= 60) { manualMode = true; commandPanel(a); }
    return;
  }
  int year, month, day, hour, minute, second;
  if (sscanf(line.c_str(),"T %d-%d-%d %d:%d:%d",&year,&month,&day,&hour,&minute,&second)==6 &&
      year>=2024 && month>=1 && month<=12 && day>=1 && day<=31 &&
      hour>=0 && hour<24 && minute>=0 && minute<60 && second>=0 && second<60) {
    struct tm date = {}; date.tm_year=year-1900; date.tm_mon=month-1;
    date.tm_mday=day; date.tm_hour=hour; date.tm_min=minute; date.tm_sec=second;
    time_t epoch=mktime(&date);
    struct timeval tv = {epoch,0};
    if (epoch>0 && settimeofday(&tv,nullptr)==0) { clockSet=true; Serial.println("# Qatar clock set"); }
    return;
  }
  Serial.println("# Commands: T YYYY-MM-DD HH:MM:SS | h | f | a 30 | m");
}

void setup() {
  Serial.begin(115200); Serial.setTimeout(30);
  unsigned long serialWaitStart = millis();
  while (!Serial && millis() - serialWaitStart < 2000) delay(10);

  setenv("TZ", "AST-3", 1); tzset(); // Qatar UTC+03:00, no daylight saving
  analogReadResolution(12);
  analogSetPinAttenuation(LDR_PIN, ADC_11db);
  analogSetPinAttenuation(NTC_PIN, ADC_11db);

  Wire.begin(SDA_MAIN,SCL_MAIN); Wire.setClock(100000);
  imuBus.begin(SDA_IMU,SCL_IMU); imuBus.setClock(100000); imuBus.setTimeOut(50);

  bhReady=lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE,BH_ADDRESS,&Wire);
  if (bhReady) bhReady=lightMeter.setMTreg(31);
  else Serial.println("# WARNING: BH1750 not found at 0x23");

  if (selectMainBus(SDA_OLED, SCL_OLED)) {
    oledReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS, true, false);
  }
  if (oledReady) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("Solar Tilt Bench");
    display.println("Initializing...");
    display.display();
    Serial.println("# OLED initialized OK (0x3C on GPIO 1/2)");
  } else {
    Serial.println("# ERROR: OLED SSD1306 not found at 0x3C (GPIO 1/2)! Check wiring.");
  }

  if (!selectMainBus(SDA_MAIN, SCL_MAIN)) bhReady = false;
  dht.begin();
  imuReady=mpu.begin(0x68,&imuBus);
  if (imuReady) {
    mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }
  if (!ledcAttach(SERVO_PIN,50,14)) Serial.println("# ERROR: PWM attach failed");
  if (imuReady) homePanel(); else { setServo(SERVO_HOME_DEG); Serial.println("# MPU6050 missing"); }
  syncClockFromHotspot();
  Serial.println("# Backup time command: T YYYY-MM-DD HH:MM:SS");
  Serial.println("time,uptime_ms,mode,class,raw_ldr_v,cal_ldr_v,ldr_lux,bh_lux,ntc_c,humidity_pct,temp_slope_cps,target_deg,servo_deg,measured_deg,error_deg,inference_us,decision_us,observed_step_to_command_ms");
  Serial.flush();
  lastDecisionMs=millis();
}

void loop() {
  unsigned long now=millis();
  handleSerial();
  updateImu(now);
  updateSensors(now);
  updateHumidity(now);
  trimServo(now);
  if (now-lastDecisionMs>=DECISION_PERIOD_MS) { lastDecisionMs=now; runDecision(now); }
  updateDisplay(now);
  delay(1);
}