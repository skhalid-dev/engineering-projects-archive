#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
// Chip-select pin used by the ESP32 to communicate with the SD card module
#define SD_CS 5
// Maximum number of EMG samples processed in one run.
// This value is limited to reduce memory usage on the ESP32.
const int MAX_SAMPLES = 3000;
// Fixed-point format used in the implementation.
// Q16.16 means 16 bits for the integer part and 16 bits for the fractional part.
const int Q = 16;
const int32_t Q_SCALE = 1 << Q;  // Scaling factor = 2^16 = 65536
// Timing parameters used to control message display and Serial Plotter speed
const unsigned long MSG_DELAY_MS   = 1500;
const unsigned long PLOT_TIME_MS   = 8000;
const unsigned long PLOT_STEP_MS   = 15;
const int PLOT_SAMPLE_SKIP = 10;
const unsigned long FINAL_WAIT_MS  = 2000;
// File paths used to store the raw and filtered EMG signals on the SD card
const char* RAW_FILE   = "/emg.txt";
const char* NOTCH_FILE = "/notch.txt";
const char* HPF_FILE   = "/hpf.txt";
const char* LPF_FILE   = "/lpf.txt";
File myFile;
// ========================== FIXED-POINT HELPER FUNCTIONS ==========================
// Saturates a 64-bit value to the valid 32-bit signed integer range.
// This prevents overflow during fixed-point filter calculations.
static inline int32_t sat32(int64_t x) {
  if (x > 2147483647LL) return 2147483647;
  if (x < -2147483648LL) return -2147483648LL;
  return (int32_t)x;
}
// Converts a Q16.16 fixed-point value back to floating-point.
// This is mainly used for printing, plotting, and writing readable values to the SD card.
static inline float qToFloat(int32_t x) {
  return (float)x / (float)Q_SCALE;
}
// Converts a floating-point sample into Q16.16 fixed-point format.
// This allows the ESP32 to process the signal using integer arithmetic.
static inline int32_t floatToQ(float x) {
  return (int32_t)(x * (float)Q_SCALE);
}
// ========================== FILTER SECTION ==========================
// Each SOSSection represents one second-order-section filter stage.
// Using SOS form improves numerical stability compared with implementing one high-order filter directly.
struct SOSSection {
  int32_t b0, b1, b2;  // Feedforward coefficients in Q16.16 format
  int32_t a1, a2;      // Feedback coefficients in Q16.16 format, with a0 assumed to be 1
  int32_t z1, z2;      // Internal filter states used by the transposed direct form structure
  // Initializes the SOS coefficients and clears previous filter states.
  void set(int32_t nb0, int32_t nb1, int32_t nb2, int32_t na1, int32_t na2) {
    b0 = nb0; b1 = nb1; b2 = nb2;
    a1 = na1; a2 = na2;
    z1 = 0; z2 = 0;
  }
  // Resets the filter memory before processing a new signal.
  // This prevents old samples from affecting the current filtering stage.
  void reset() {
    z1 = 0;
    z2 = 0;
  }
  // Processes one EMG sample through a single SOS filter section.
  // The calculations are performed in 64-bit first to reduce overflow risk,
  // then scaled back to Q16.16 format.
  int32_t process(int32_t x) {
    // Transposed direct form II implementation:
    // y[n] = b0*x[n] + z1
    int64_t y64 = ((int64_t)b0 * x) + ((int64_t)z1 << Q);
    int32_t y = sat32(y64 >> Q);
    // Update first state:
    // z1 = b1*x[n] - a1*y[n] + z2
    z1 = sat32((((int64_t)b1 * x) - ((int64_t)a1 * y) + ((int64_t)z2 << Q)) >> Q);
    // Update second state:
    // z2 = b2*x[n] - a2*y[n]
    z2 = sat32((((int64_t)b2 * x) - ((int64_t)a2 * y)) >> Q);
    return y;
  }
};
// Number of second-order sections used in each filter stage
const int NOTCH_N = 1;
const int HPF_N   = 9;
const int LPF_N   = 6;
// Filter objects for the notch, high-pass, and low-pass stages
SOSSection notchSec[NOTCH_N];
SOSSection hpfSec[HPF_N];
SOSSection lpfSec[LPF_N];
// ========================== FILTER COEFFICIENTS ==========================
// Notch filter coefficients converted from MATLAB to Q16.16 format.
// This stage is used to reduce 50 Hz powerline interference.
const int32_t notchSOS[NOTCH_N][5] = {
  { 65363, -129119, 65363, -129119, 65185 }
};
// High-pass filter coefficients in Q16.16 format.
// This stage removes low-frequency drift and motion artifacts from the EMG signal.
const int32_t hpfSOS[HPF_N][5] = {
  { 65536, -65536,       0,  -61093,       0 },
  { 65536, -131072,  65536, -122336,   57104 },
  { 65536, -131072,  65536, -122760,   57500 },
  { 65536, -131072,  65536, -123380,   58183 },
  { 65536, -131072,  65536, -123590,   59120 },
  { 65536, -131072,  65536, -125440,   60250 },
  { 65536, -131072,  65536, -126760,   61589 },
  { 65536, -131072,  65536, -128290,   63096 },
  { 65536, -131072,  65536, -129900,   64721 }
};
// Low-pass filter coefficients in Q16.16 format.
// This stage attenuates high-frequency noise while preserving useful EMG activity.
const int32_t lpfSOS[LPF_N][5] = {
  { 1996, 3993, 1996,  -87962, 29603 },
  { 1996, 3993, 1996,  -89640, 31411 },
  { 1996, 3993, 1996,  -93061, 35114 },
  { 1996, 3993, 1996,  -98376, 40862 },
  { 1996, 3993, 1996, -105769, 48857 },
  { 1996, 3993, 1996, -115448, 59330 }
};
// Gain values applied after filter chains when required.
// The HPF gain compensates the output amplitude after cascaded SOS filtering.
const int32_t hpfGain = 44847;  // Approximately 0.6842 in Q16.16 format
const int32_t lpfGain = 65536;  // Unity gain in Q16.16 format
// ========================== SIGNAL BUFFERS ==========================
// Buffers used to store the EMG signal at different filtering stages.
// Fixed-size arrays are used instead of dynamic allocation to improve reliability on ESP32.
int32_t rawSignal[MAX_SAMPLES];
int32_t notchSignal[MAX_SAMPLES];
int32_t hpfSignal[MAX_SAMPLES];
int32_t finalFiltered[MAX_SAMPLES];
int32_t stageBuffer[MAX_SAMPLES];
int finalCount = 0;
// ========================== STATUS MESSAGE FUNCTION ==========================
// Prints a clear stage message to the Serial Monitor.
// This makes it easier to follow the processing sequence during execution.
void stageMessage(const char* msg) {
  Serial.println();
  Serial.println("================================");
  Serial.println(msg);
  Serial.println("================================");
  delay(MSG_DELAY_MS);
}
// ========================== FILTER INITIALIZATION ==========================
// Loads all SOS coefficients into their corresponding filter objects.
// This function must be called once before any filtering operation.
void initFilters() {
  for (int i = 0; i < NOTCH_N; i++) {
    notchSec[i].set(notchSOS[i][0], notchSOS[i][1], notchSOS[i][2], notchSOS[i][3], notchSOS[i][4]);
  }
  for (int i = 0; i < HPF_N; i++) {
    hpfSec[i].set(hpfSOS[i][0], hpfSOS[i][1], hpfSOS[i][2], hpfSOS[i][3], hpfSOS[i][4]);
  }
  for (int i = 0; i < LPF_N; i++) {
    lpfSec[i].set(lpfSOS[i][0], lpfSOS[i][1], lpfSOS[i][2], lpfSOS[i][3], lpfSOS[i][4]);
  }
}
// Reset functions clear the memory of each filter before processing.
// This ensures each stage starts from zero initial conditions.
void resetNotch() {
  for (int i = 0; i < NOTCH_N; i++) notchSec[i].reset();
}
void resetHPF() {
  for (int i = 0; i < HPF_N; i++) hpfSec[i].reset();
}
void resetLPF() {
  for (int i = 0; i < LPF_N; i++) lpfSec[i].reset();
}
// Processes one sample through the notch filter chain.
int32_t processNotch(int32_t x) {
  for (int i = 0; i < NOTCH_N; i++) x = notchSec[i].process(x);
  return x;
}
// Processes one sample through the high-pass filter chain.
// The final gain is applied after all SOS sections.
int32_t processHPF(int32_t x) {
  for (int i = 0; i < HPF_N; i++) x = hpfSec[i].process(x);
  x = sat32(((int64_t)x * hpfGain) >> Q);
  return x;
}
// Processes one sample through the low-pass filter chain.
int32_t processLPF(int32_t x) {
  for (int i = 0; i < LPF_N; i++) {
    x = lpfSec[i].process(x);
  }
  return x;
}
// ========================== BASIC SD TEXT FUNCTION ==========================
// Reads and prints the content of a text file from the SD card.
// This is mainly used to preview the final filtered output file.
void ReadFile(const char * path) {
  myFile = SD.open(path, FILE_READ);
  if (myFile) {
    Serial.printf("Reading file from %s\n", path);
    while (myFile.available()) {
      Serial.write(myFile.read());
    }
    myFile.close();
  } else {
    Serial.printf("error opening %s\n", path);
  }
}
// ========================== SD SAMPLE READ AND WRITE FUNCTIONS ==========================
// Reads one valid line from the SD file and removes extra spaces or carriage returns.
// This improves robustness when reading EMG samples saved as text.
bool readLine(File &file, char *buffer, size_t len) {
  size_t n = file.readBytesUntil('\n', buffer, len - 1);
  if (n == 0) return false;
  buffer[n] = '\0';
  // Remove trailing carriage return, spaces, and tabs.
  while (n > 0 && (buffer[n - 1] == '\r' || buffer[n - 1] == ' ' || buffer[n - 1] == '\t')) {
    buffer[n - 1] = '\0';
    n--;
  }
  // Skip leading spaces and tabs before converting the sample value.
  char *start = buffer;
  while (*start == ' ' || *start == '\t') start++;
  if (*start == '\0') return false;
  if (start != buffer) memmove(buffer, start, strlen(start) + 1);
  return true;
}
// Writes fixed-point EMG samples to the SD card as floating-point values.
// Saving values in readable decimal form makes offline analysis easier.
void writeSamplesQ(const char* path, const int32_t* data, int count, const char* stageName) {
  if (SD.exists(path)) SD.remove(path);
  myFile = SD.open(path, FILE_WRITE);
  if (!myFile) {
    Serial.printf("error opening %s\n", path);
    return;
  }
  Serial.printf("Writing %s to SD card -> %s\n", stageName, path);
  for (int i = 0; i < count; i++) {
    myFile.println(qToFloat(data[i]), 8);
  }
  myFile.close();
  Serial.println("Write completed.");
}
// Reads EMG samples from the SD card and converts them to Q16.16 format.
// The function stops when the file ends or when maxCount samples are reached.
int readSamplesQ(const char* path, int32_t* data, int maxCount, const char* stageName) {
  myFile = SD.open(path, FILE_READ);
  if (!myFile) {
    Serial.printf("error opening %s\n", path);
    return 0;
  }
  Serial.printf("Reading %s from %s\n", stageName, path);
  char lineBuf[32];
  int count = 0;
  while (myFile.available() && count < maxCount) {
    if (!readLine(myFile, lineBuf, sizeof(lineBuf))) continue;
    data[count++] = floatToQ((float)atof(lineBuf));
  }
  myFile.close();
  Serial.println("Read completed.");
  return count;
}
// ========================== EMG PERFORMANCE METRICS ==========================
// Computes the Mean Absolute Value of the EMG signal.
// MAV is commonly used to represent the average muscle activation level.
float computeMAV(const int32_t* x, int N) {
  if (N <= 0) return 0.0f;
  double sum = 0.0;
  for (int i = 0; i < N; i++) {
    sum += fabs(qToFloat(x[i]));
  }
  return (float)(sum / N);
}
// Estimates SNR by considering the final filtered signal as the useful signal
// and the difference between the raw and filtered signals as the removed noise.
float computeEstimatedSNR(int N) {
  if (N <= 0) return 0.0f;
  double signalEnergy = 0.0;
  double noiseEnergy  = 0.0;
  for (int i = 0; i < N; i++) {
    float clean = qToFloat(finalFiltered[i]);
    float noisy = qToFloat(rawSignal[i]);
    float noise = noisy - clean;
    signalEnergy += (double)clean * clean;
    noiseEnergy  += (double)noise * noise;
  }
  // Prevent division by zero when the estimated noise energy is extremely small.
  if (noiseEnergy <= 1e-12) noiseEnergy = 1e-12;
  return 10.0f * log10(signalEnergy / noiseEnergy);
}
// Prints the main evaluation metrics before and after filtering.
void printMetrics(int count) {
  Serial.println();
  Serial.println("===== EMG Metrics =====");
  Serial.print("MAV before filtering: ");
  Serial.println(computeMAV(rawSignal, count), 8);
  Serial.print("MAV after filtering:  ");
  Serial.println(computeMAV(finalFiltered, count), 8);
  Serial.print("Estimated SNR after filtering (dB): ");
  Serial.println(computeEstimatedSNR(count), 2);
}
// ========================== SERIAL PLOTTER FUNCTION ==========================
// Sends two signals to the Serial Plotter for visual comparison.
// The sample skipping is used to zoom out and make the waveform easier to observe.
void plotTwoSignals(const int32_t* sig1, const int32_t* sig2, int count, const char* title) {
  stageMessage(title);
  unsigned long startTime = millis();
  int idx = 0;
  while (millis() - startTime < PLOT_TIME_MS) {
    Serial.print(qToFloat(sig1[idx]), 6);
    Serial.print(",");
    Serial.println(qToFloat(sig2[idx]), 6);
    idx += PLOT_SAMPLE_SKIP;
    if (idx >= count) idx = 0;
    delay(PLOT_STEP_MS);
  }
  delay(MSG_DELAY_MS);
}
// ========================== FILTERING STAGES ==========================
// Reads the raw EMG signal, applies the 50 Hz notch filter,
// plots the comparison, and saves the notch-filtered result to the SD card.
void applyNotchStage(int count) {
  stageMessage("Reading raw samples from SD card...");
  int readCount = readSamplesQ(RAW_FILE, stageBuffer, count, "raw samples");
  if (readCount <= 0) return;
  stageMessage("Applying Notch Filter...");
  resetNotch();
  for (int i = 0; i < readCount; i++) {
    notchSignal[i] = processNotch(stageBuffer[i]);
  }
  plotTwoSignals(rawSignal, notchSignal, readCount, "Plotting Raw vs Notch Filtered...");
  stageMessage("Writing Notch Filtered Samples to SD Card...");
  writeSamplesQ(NOTCH_FILE, notchSignal, readCount, "Notch filtered samples");
}
// Reads the notch-filtered signal, applies the high-pass filter,
// plots the comparison, and saves the HPF result to the SD card.
void applyHPFStage(int count) {
  stageMessage("Reading Notch Filtered Samples from SD card...");
  int readCount = readSamplesQ(NOTCH_FILE, stageBuffer, count, "Notch filtered samples");
  if (readCount <= 0) return;
  stageMessage("Applying High-Pass Filter...");
  resetHPF();
  for (int i = 0; i < readCount; i++) {
    hpfSignal[i] = processHPF(stageBuffer[i]);
  }
  plotTwoSignals(rawSignal, hpfSignal, readCount, "Plotting Raw vs HPF Filtered...");
  stageMessage("Writing HPF Filtered Samples to SD Card...");
  writeSamplesQ(HPF_FILE, hpfSignal, readCount, "HPF filtered samples");
}
// Reads the high-pass-filtered signal, applies the low-pass filter,
// plots the final comparison, and saves the fully filtered signal.
void applyLPFStage(int count) {
  stageMessage("Reading HPF Filtered Samples from SD card...");
  int readCount = readSamplesQ(HPF_FILE, stageBuffer, count, "HPF filtered samples");
  if (readCount <= 0) return;
  stageMessage("Applying Low-Pass Filter...");
  resetLPF();
  for (int i = 0; i < readCount; i++) {
    finalFiltered[i] = processLPF(stageBuffer[i]);
  }
  plotTwoSignals(rawSignal, finalFiltered, readCount, "Plotting Raw vs LPF Filtered...");
  stageMessage("Writing LPF Filtered Samples to SD Card...");
  writeSamplesQ(LPF_FILE, finalFiltered, readCount, "LPF filtered samples");
}
// ========================== FULL PROCESSING FLOW ==========================
// Executes the complete EMG processing pipeline:
// raw signal reading, notch filtering, high-pass filtering,
// low-pass filtering, metric calculation, and final file preview.
void runFullProcess() {
  // Remove previous output files to avoid mixing old and new results.
  if (SD.exists(NOTCH_FILE)) SD.remove(NOTCH_FILE);
  if (SD.exists(HPF_FILE))   SD.remove(HPF_FILE);
  if (SD.exists(LPF_FILE))   SD.remove(LPF_FILE);
  stageMessage("Reading initial raw EMG samples from raw.txt ...");
  finalCount = readSamplesQ(RAW_FILE, rawSignal, MAX_SAMPLES, "raw EMG samples");
  if (finalCount <= 0) {
    Serial.println("No samples found in raw.txt");
    return;}
  applyNotchStage(finalCount);
  applyHPFStage(finalCount);
  applyLPFStage(finalCount);
  stageMessage("Computing MAV and SNR metrics...");
  printMetrics(finalCount);
  stageMessage("Previewing final LPF file...");
  ReadFile(LPF_FILE);
  Serial.println();
  Serial.println("Processing complete. Plotting stopped.");
  delay(FINAL_WAIT_MS);}
// ========================== MAIN PROGRAM ==========================
void setup() {
  // High baud rate is used because the ESP32 sends many samples to the Serial Plotter.
  Serial.begin(921600);
  delay(1000);
  // Initialize all digital filters before processing the EMG signal.
  initFilters();
  // Initialize the SD card. If initialization fails, the program stops.
  if (!SD.begin(SD_CS)) {
    Serial.println("SD card initialization failed");
    return;}
  Serial.println("System ready. SD Card Detected");
  Serial.println("Starting staged SD-card filtering demo...");
  delay(2000);
  runFullProcess();
}
void loop() {
  // Empty loop because the full EMG processing sequence is executed once in setup().
}