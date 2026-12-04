// This sketch combines functionality for RFID access control, environmental monitoring (DHT11, MQ-2),
// and security (PIR) using a Raspberry Pi Pico (RP2040) based board.

// --- 1. LIBRARY INCLUDES ---
// Core Libraries
#include <Wire.h>           // For I2C communication (LCD)
#include <SPI.h>            // For SPI communication (RFID)
// The following headers are specific to the RP2040 SDK functions used for ADC/PWM control.
#include <hardware/adc.h>   // For Pico's native ADC functions (used for MQ-2 and Joystick)
#include <hardware/pwm.h>   // Pico PWM functions (included for completeness)

// Component Libraries
#include <LiquidCrystal_I2C.h> // For LCD 1602
#include <MFRC522.h>           // For RFID Module
#include <DHT.h>               // For DHT11 sensor
#include <Servo.h>             // For Door Servo

// --- 2. PIN DEFINITIONS (Raspberry Pi Pico GPIO) ---
// Display & I2C
#define PIN_I2C_SDA     0      // GPIO 0 SDA LCD
#define PIN_I2C_SCL     1      // GPIO 1 SCL LCD
#define LCD_ADDR        0x27   // Common I2C address for 1602 LCD

// Sensors and Outputs
#define PIN_PIR         2      // GPIO 2 PIR Motion Sensor (Digital Input)
#define PIN_JOYSTICK_SW 3      // GPIO 3 Digital Pin Joystick Button
#define PIN_MQ2_DIGITAL 4      // GPIO 4 MQ-2 Sensor Digital Pin (Digital Input)
#define PIN_FAN_IN1     6      // GPIO 6 MX1508 IN1 (Fan Motor Control)
#define PIN_FAN_IN2     7      // GPIO 7 MX1508 IN2 (Fan Motor Control)
#define PIN_SERVO       8      // GP8 Servo Motor
#define PIN_RGB_RED     10     // GP10 Red LED
#define PIN_RGB_GREEN   11     // GP11 Green LED
#define PIN_RGB_YELLOW  12     // GP12 Yellow LED
#define PIN_BUZZER      13     // GP13 Buzzer (PWM for tone())
#define PIN_RFID_IRQ    15     // GPIO 15 IRQ (Interrupt Request)
#define PIN_RFID_MISO   16     // GP16 MISO
#define PIN_RFID_SS     17     // GP17 SDA (Chip Select/Slave Select)
#define PIN_RFID_SCK    18     // GP18 SCK
#define PIN_RFID_MOSI   19     // GP19 MOSI
#define PIN_DHT         20     // GPIO 20 DHT11 Sensor
#define PIN_RFID_RST    22     // GPIO 22 RST (Reset)

// Analog Inputs (Pico ADC Channels)
#define PIN_JOYSTICK_VX 26     // GPIO 26 Joystick Vx (Analog Input: ADC0)
#define PIN_JOYSTICK_VY 27     // GPIO 27 Joystick Vy (Analog Input: ADC1)
#define PIN_MQ2_ANALOG  28     // GPIO 28 AO MQ-2 sensor (Analog Input: ADC2)

// --- 3. OBJECT INSTANTIATION ---
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
DHT dht(PIN_DHT, DHT11); 
MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST); 
Servo doorServo; //Servo is the library and instanitiating it with a variable door servo creates it as an object so we can use functions from the servo library

// --- 4. SYSTEM STATE VARIABLES ---
// Modes: 0: Menu, 1: Auto Climate, 2: Security, 3: Scan Card, 4: Door Control, 5: Admin
int system_mode = 0; 
bool alarm_active = false;
bool door_open = false;

long last_dht_read_time = 0;
const long DHT_READ_INTERVAL = 5000;
long last_mq2_read_time = 0;
const long MQ2_READ_INTERVAL = 1000; //for mq2 take reading every 1sec
const int BUZZER_FREQUENCY = 1000;
const long BUTTON_HOLD_THRESHOLD = 500; // Time (ms) to distinguish a quick tap from a held press

// Sensor Data
float temperature_c = 0.0;
int humidity = 0;
float heat_index = 0.0;
int mq2_reading = 0; // Raw analog value (0-4095)
float mq2_ppm = 0.0;

// Access Control
const String authorized = "62 2C 11 06"; 
const String unauthorized = "C0 D4 57 5F"; 
String last_scanned_uid = "SCANNING";//Stores the last UID scanned and displays on the lcd
String access_status = "---";//whether the rfid is authorized or denied, it is stored in this variable
long status_display_time = 0; // Used for 3s display timers

// Thresholds and Averaging
const int MQ2_READING_COUNT = 10;
int mq2_readings[MQ2_READING_COUNT];
int mq2_index = 0;
float avg_mq2_reading = 0.0;
int gas_ppm_threshold = 1200; 

// Door Control Constants & State
const int MAX_SERVO_ANGLE = 180; // Full open range
int current_door_angle = 0; // Tracks the current servo angle
// New state: 0: Closed (0deg), 1: Open (180deg). Tracks the discrete toggle state.
int door_toggle_state = 0; 

// Update MAX_MODE for navigation
const int MAX_MODE = 5; // Modes are 0, 1, 2, 3, 4, 5

// ADMIN MODE VARIABLES
int authorized_card_count = 1; // Start with 1 authorized card (stores the number of authorized cards)
bool admin_mode_active = false; //Initially the admin mode is unused
bool card_scanned_in_admin = false; //Initially no card scanned, when authorized card scanned, this variable becomes true 
int admin_sub_mode = 0; // 0: Scan card, 1: Menu, 2: Register, 3: Remove, 4: Gas Threshold
String temp_uid = ""; //Temporary variable thats tores the authorized UID while the admin mode is active
String user_input = ""; //Stores the submode user input
unsigned long last_serial_check = 0;
unsigned long admin_sub_screen_start_time = 0;
unsigned long last_joystick_check = 0;
const long JOYSTICK_CHECK_INTERVAL = 100;

// LCD Display State Variables (to prevent flickering)
int last_admin_sub_mode = -1; // stores the last program mode which current mode is 1
String last_display_line0 = ""; //stores the content of last mode (row 0 on lcd)
String last_display_line1 = ""; //stores the content of last mode (row 1 on lcd)

// --- 5. FUNCTION PROTOTYPES ---
void handle_rfid_scan(); //function called whenever a keyfob/card is scanned in scan mode
void handle_pir_interrupt(); // sounds the buzzer and red led whenever PIR sensor detects motion
void update_system_mode(int new_mode); //increments the mode whenever the joystick is moved
void read_dht_sensor(); 
void calculate_heat_index(float t, int h); 
void read_mq2_sensor();
void update_lcd(); //changes the lcd display whenever we move the joystick (system mode changes)
void set_rgb_status(int r, int g, int y); //smoke detected: yellow led on, intrduer spot: red led on normal status: green led on
void sound_buzzer_alarm(bool on);
void accessGrantedFeedback(); 
void accessDeniedFeedback();
void open_door(int angle);
void close_door();
void set_door_angle(int angle);
void fan_control(bool on);
void process_joystick_input(); 
void handle_door_control_mode();

// ADMIN MODE FUNCTIONS
void handle_admin_mode();
void process_admin_serial_input();
void reset_admin_mode();
void handle_admin_auto_return();
bool check_joystick_movement();

// LCD HELPER FUNCTIONS
void update_lcd_line(int line, const String& content);
void update_admin_lcd();

// --- 6. HELPER FUNCTIONS ---

/**
 * Converts the MFRC522 byte array UID to a space-separated, uppercase String
 * required for comparison (e.g., "62 2C 11 06").
 */// thier are data inside but we extract the unique identifier in the code
String uidToString(byte *buffer, byte bufferSize) {
  String uidString = "";
  for (byte i = 0; i < bufferSize; i++) {
    String hexByte = String(buffer[i], HEX);
    if (hexByte.length() == 1) {
      uidString += "0";
    }
    uidString += hexByte;
    if (i < bufferSize - 1) {
      uidString += " ";
    }
  }
  uidString.toUpperCase();//converts to upper case for the display
  return uidString;
}

/**
 * Provides feedback for access denied: triple beep (uses tone/PWM for sound).
 */
void accessDeniedFeedback() { //trggers the buzzer triple times
    for (int i = 0; i < 3; i++) {
        tone(PIN_BUZZER, 500, 50); //sets the frequency of note to 500Hz and 50 is duration in ms
        delay(50);
        noTone(PIN_BUZZER); //note is stopped ringing
        delay(50);
    }
}

// --- 7. INITIAL SETUP ---
void setup() {
    Serial.begin(9600);
    while(!Serial);

    // Initialize GPIOs (Digital I/O)
    pinMode(PIN_PIR, INPUT);
    pinMode(PIN_JOYSTICK_SW, INPUT_PULLUP);
    pinMode(PIN_MQ2_DIGITAL, INPUT);
    pinMode(PIN_FAN_IN1, OUTPUT);
    pinMode(PIN_FAN_IN2, OUTPUT);
    pinMode(PIN_RGB_RED, OUTPUT);
    pinMode(PIN_RGB_GREEN, OUTPUT);
    pinMode(PIN_RGB_YELLOW, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);

    // Initialize ADC for Joystick and MQ-2 Analog (RP2040 Specific)
    adc_init();
    adc_gpio_init(PIN_JOYSTICK_VX); // GP26 -> ADC Channel 0
    adc_gpio_init(PIN_JOYSTICK_VY); // GP27 -> ADC Channel 1
    adc_gpio_init(PIN_MQ2_ANALOG); // GP28 -> ADC Channel 2

    // Initial Actuator State
    set_rgb_status(0, 1, 0); // Green (Normal)
    sound_buzzer_alarm(false);
    fan_control(false);
    
    // Attach Servo
    doorServo.attach(PIN_SERVO);
    close_door(); // Ensure door is closed at startup (0 degrees)

    // Initialize I2C and LCD
    Wire.setSDA(PIN_I2C_SDA);
    Wire.setSCL(PIN_I2C_SCL);
    Wire.begin();
    lcd.init();
    lcd.backlight();
    lcd.clear();
    
    // Startup message
    lcd.setCursor(0, 0);
    lcd.print("Smart Home System");
    lcd.setCursor(0, 1);
    lcd.print("Pico Initiated");
    delay(1000); 

    // Initialize DHT sensor
    dht.begin();

    // Initialize RFID (SPI)
    SPI.begin();
    rfid.PCD_Init();

    // Setup Interrupts
    attachInterrupt(digitalPinToInterrupt(PIN_PIR), handle_pir_interrupt, RISING);

    // Initial LCD Display
    update_system_mode(0); // Start in Modes Menu

    // Pre-fill MQ2 buffer
    for (int i = 0; i < MQ2_READING_COUNT; i++) { //MQ2 reading count is 10 Line 82
        mq2_readings[i] = 0;
    }
    
    Serial.println("System Ready - Admin Mode Available"); 
}

// --- 8. MAIN LOOP ---
void loop() {
    unsigned long current_time = millis(); //stores the program current running time in milliseconds
    static unsigned long last_debug = 0;
    static int last_debug_mode = -1;
    
    if (current_time - last_debug > 1000) {
        if (system_mode != last_debug_mode) {
            Serial.print("Current Mode: ");
            Serial.println(system_mode);
            last_debug_mode = system_mode;
        }
        last_debug = current_time;
    }
   
    // 8.1. Periodic Sensor Readings
    if (current_time - last_dht_read_time >= DHT_READ_INTERVAL) { //dht sensor takes readings every 5s whenever difference of (current_time - last_dht_read_time >= 5000)
        read_dht_sensor();                                         //5000ms
        last_dht_read_time = current_time;
    }

    if (current_time - last_mq2_read_time >= MQ2_READ_INTERVAL) {
        read_mq2_sensor();                       //1000ms
        last_mq2_read_time = current_time;  
    }
    
    // 8.2. Handle Global Alarm and Actuator Control
    bool gas_alarm_condition = mq2_ppm > (float)gas_ppm_threshold;    //if mq2 ppm exceeds threshold boolean variable is true otherwise false
    
    if (gas_alarm_condition) {
        // Gas alarm (highest priority, required for Mode 1) // if statement controls the leds fans and buzzer
        set_rgb_status(0, 0, 1); // Yellow LED ON
        fan_control(true);
        sound_buzzer_alarm(true);
    } else if (alarm_active) {
        // Security alarm (PIR)
        set_rgb_status(1, 0, 0); // Red LED ON
        sound_buzzer_alarm(true);
        fan_control(false);
    } else {
        // Normal operation
        set_rgb_status(0, 1, 0); // Green LED ON
        sound_buzzer_alarm(false);
        fan_control(false);
    }

    // 8.3. Handle User Input (Joystick and Card Scanning)
    process_joystick_input(); // Handles Mode 0-5 transitions
    
    // Handle door control if in Mode 4
    if (system_mode == 4) {
        handle_door_control_mode();
    }
    
    // Handle admin mode if in Mode 5
    if (system_mode == 5) {
        handle_admin_mode();
    }
    
    // Handle RFID scanning in appropriate modes
    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) { //If card exists and we read it uid its true
        if (system_mode == 3 || (system_mode == 2 && alarm_active)) {  //3 is rfid mode and 2 is pir mode
            handle_rfid_scan(); // Normal access control 
        } else if (system_mode == 5 && admin_sub_mode == 0) { 
            // Admin authentication scan
            String scanned_uid = uidToString(rfid.uid.uidByte, rfid.uid.size);
            rfid.PICC_HaltA();
            rfid.PCD_StopCrypto1();
            
            if (scanned_uid.equals(authorized)) {
                card_scanned_in_admin = true;
                admin_sub_mode = 1; // Move to admin menu
                temp_uid = scanned_uid;
                Serial.println("Admin authenticated successfully!");
                Serial.println("Options: 1=Register Card, 2=Remove Card, 3=Adjust Gas Threshold");
            } else {
                Serial.println("Unauthorized card for admin access");
                accessDeniedFeedback();
            }
        }
    }

    // 8.4. LCD Update and Mode 2 Alarm Timeout Logic
    update_lcd();

    // Mode 2 Alarm Timeout: Display for 3s, then switch to Mode 3
    if (system_mode == 2 && alarm_active && (millis() - status_display_time > 3000)) {
        alarm_active = false;
        update_system_mode(3); 
    }

    delay(50); // Small delay for loop stability
}

// --- 9. SENSOR AND HARDWARE HANDLERS ---

/**
 * Handles the interrupt triggered by the PIR sensor detecting motion.
 */
void handle_pir_interrupt() {
    // The interrupt is triggered on RISING edge (motion starts)
    if (digitalRead(PIN_PIR) == HIGH) {
        if (system_mode == 2 && alarm_active == false) { // Security Mode and not already alarming
            alarm_active = true;
            // Start the 3s timer for display clear
            status_display_time = millis(); 
        }
    }
}

/**
 * Handles the RFID card scan and verification process.
 */
void handle_rfid_scan() {  // RFID and door checks if the rfid tag is authorized or not opens the door if authroized
    // 1. Get UID string
    last_scanned_uid = uidToString(rfid.uid.uidByte, rfid.uid.size);
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();

    bool authorized_scan = false;

    // 2. Check Authorization
    if (last_scanned_uid.equals(authorized)) {
        authorized_scan = true;
    }
    
    // 3. Set Status and Action
    if (authorized_scan) {
        // Access Granted - Open Door & Clear Alarm if needed
        accessGrantedFeedback();
        if (alarm_active) {
            alarm_active = false; // Clear security alarm
            access_status = "Verified";
        } else {
            access_status = "Accepted"; 
            open_door(MAX_SERVO_ANGLE); // Open to 180 degrees
            delay(1500); 
            close_door();
        }
    } else {
        // Access Denied - Buzzer Alarm (PWM signal already in the function)
        accessDeniedFeedback();
        access_status = "Denied";
    }

    // Start 3s timer for status message on LCD
    status_display_time = millis(); 
}

/**
 * Provides feedback for access granted: short beep.
 */
void accessGrantedFeedback() {
    tone(PIN_BUZZER, 1500, 100);
    delay(100);
    noTone(PIN_BUZZER);
}

/**
 * Reads the DHT11 sensor and updates global variables.
 */
void read_dht_sensor() {
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {   //isnan means is not a number 
        // Serial.println("Failed to read from DHT sensor!");
        return;
    }

    humidity = (int)h; 
    temperature_c = t;
    calculate_heat_index(t, h);
}

/**
 * Calculates the Heat Index (HI).
 */
void calculate_heat_index(float t, int h) {
    // HI formula is robust using the DHT library
    float T_F = (t * 1.8) + 32.0;
    float HI_F = dht.computeHeatIndex(T_F, (float)h, false); 
    heat_index = (HI_F - 32.0) * 5.0 / 9.0;
}

/**
 * Reads the MQ-2 analog sensor, updates the moving average, and calculates PPM.
 */
void read_mq2_sensor() {
    // Select ADC Channel 2 (GP28) for the MQ-2 sensor
    adc_select_input(2); 
    int current_reading = adc_read();
    
    mq2_reading = current_reading;

    // 10-point Moving Average calculation
    avg_mq2_reading = avg_mq2_reading - (float)mq2_readings[mq2_index] / (float)MQ2_READING_COUNT;
    mq2_readings[mq2_index] = current_reading;
    avg_mq2_reading = avg_mq2_reading + (float)mq2_readings[mq2_index] / (float)MQ2_READING_COUNT;
    
    mq2_index++;
    if (mq2_index >= MQ2_READING_COUNT) {
        mq2_index = 0;
    }

    // Simple Linear Conversion for PPM based on moving average
    // The Pico ADC is 12-bit, max value 4095. Assuming 5000ppm max range for simple scaling.
    mq2_ppm = avg_mq2_reading * (5000.0 / 4095.0);
}

/**
 * Sets the RGB LED color.
 */
void set_rgb_status(int r, int g, int y) {
    digitalWrite(PIN_RGB_RED, LOW);
    digitalWrite(PIN_RGB_GREEN, LOW);
    digitalWrite(PIN_RGB_YELLOW, LOW);

    if (r == 1) { digitalWrite(PIN_RGB_RED, HIGH); } 
    if (g == 1) { digitalWrite(PIN_RGB_GREEN, HIGH); } 
    if (y == 1) { digitalWrite(PIN_RGB_YELLOW, HIGH); }
}

/**
 * Controls the PWM buzzer alarm.
 */
void sound_buzzer_alarm(bool on) {
    if (on) {
        tone(PIN_BUZZER, BUZZER_FREQUENCY);
    } else {
        noTone(PIN_BUZZER);
    }
}

/**
 * Controls the fan (ventilation).
 */
void fan_control(bool on) {
    if (on) {
        // Simple ON (Forward) control
        digitalWrite(PIN_FAN_IN1, HIGH);
        digitalWrite(PIN_FAN_IN2, LOW);
    } else {
        // Stop
        digitalWrite(PIN_FAN_IN1, LOW);
        digitalWrite(PIN_FAN_IN2, LOW);
    }
}

/**
 * Sets the door servo to a specific angle, ensuring it stays within bounds.
 */
void set_door_angle(int angle) {
    if (angle < 0) angle = 0;
    if (angle > MAX_SERVO_ANGLE) angle = MAX_SERVO_ANGLE;

    if (current_door_angle != angle) {
        doorServo.write(angle);
        current_door_angle = angle;
        door_open = (angle > 0);
    }
}

/**
 * Opens the door to a specific angle.
 */
void open_door(int angle) {
    set_door_angle(angle);
}

/**
 * Closes the door (0 degrees).
 */
void close_door() {
    set_door_angle(0);
}

/**
 * Processes joystick input specifically for Mode 4 (Door Control).
 * Handles both button-press toggling (0/180) and analog variable control 
 * only when the button is held.
 */
void handle_door_control_mode() {
    bool button_is_down = (digitalRead(PIN_JOYSTICK_SW) == LOW); // only when the button is held.
    static unsigned long last_button_time = 0;
    static unsigned long last_release_time = 0;
    const long BUTTON_DEBOUNCE = 300;
    
    static bool button_was_down = false;
    static bool analog_override_active = false;

    // --- 1. Detect Button Press Start ---
    if (button_is_down && !button_was_down) {
        last_button_time = millis();
    }
    button_was_down = button_is_down;

    // --- 2. Check for Analog Hold/Override ---
    if (button_is_down && (millis() - last_button_time > BUTTON_HOLD_THRESHOLD)) {
        // Button is held - Activate analog override
        analog_override_active = true;
        
        // Read analog Vx
        adc_select_input(0); 
        int vx = adc_read();
        
        // Mapping: Vx 0 -> 180, Vx 4095 -> 0 (User's specific reversed mapping)
        int new_angle = map(vx, 0, 4095, MAX_SERVO_ANGLE, 0);
        
        // Apply angle
        set_door_angle(new_angle);
        
        // Update display state to reflect analog control (0=closed, 1=open)
        door_toggle_state = (current_door_angle > 0) ? 1 : 0;
        
    } else if (!button_is_down && analog_override_active) {
        // Button released after holding - Exit analog override
        analog_override_active = false;
        last_release_time = millis(); // Set release time for tap check
        // Door stays at last controlled angle.
        
    }
    
    // --- 3. Quick Tap Toggle (Discrete Positions) ---
    // Only execute if the button was just released, and it was NOT a hold, and debounce allows it
    if (!button_is_down && button_was_down && !analog_override_active && (millis() - last_button_time < BUTTON_HOLD_THRESHOLD) && (millis() - last_release_time > BUTTON_DEBOUNCE)) {
        
        // Toggle between 0 (closed) and 180 (open)
        if (current_door_angle == 0) {
            set_door_angle(MAX_SERVO_ANGLE); // Open (180)
            door_toggle_state = 1; // Open state
        } else {
            set_door_angle(0); // Close (0)
            door_toggle_state = 0; // Closed state
        }
        last_release_time = millis();
    }
    
    // Safety clear for the next loop run
    if (!button_is_down) {
      analog_override_active = false;
    }
}

/**
 * Processes joystick movement for menu navigation.
 * Cycles mode 0 -> 1 -> 2 -> 3 -> 4 -> 5 -> 0 based on Vx input.
 * FIXED: Mode navigation works even when button is pressed.
 */
void process_joystick_input() {
    // Read analog values (Pico ADC is 12-bit, max 4095)
    adc_select_input(0); // Vx (ADC Channel 0 / GP26)
    int vx = adc_read();
    
    static unsigned long last_nav_time = 0;
    static const long NAV_DELAY = 300; // Debounce delay
    
    // Use higher/lower thresholds for movement detection
    bool navigate_forward = (vx > 4000); 
    bool navigate_backward = (vx < 200);
    
    if ((navigate_forward || navigate_backward) && (millis() - last_nav_time > NAV_DELAY)) {
        
        last_nav_time = millis();
        int next_mode = system_mode; 

        if (navigate_forward) {
            next_mode++;
            if (next_mode > MAX_MODE) { next_mode = 0; }
        } else if (navigate_backward) {
            next_mode--;
            if (next_mode < 0) { next_mode = MAX_MODE; }
        }
        
        if (next_mode != system_mode) {
            update_system_mode(next_mode);
        }
    }
}

// --- ADMIN MODE FUNCTIONS ---

/**
 * Checks if joystick has been moved significantly
 */
bool check_joystick_movement() {
    static unsigned long last_check = 0;
    static int last_vx = 2048;
    static int last_vy = 2048;
    
    if (millis() - last_check < JOYSTICK_CHECK_INTERVAL) {
        return false;
    }
    
    last_check = millis();
    
    adc_select_input(0);
    int vx = adc_read();
    adc_select_input(1);
    int vy = adc_read();
    
    // Check if joystick has moved significantly from neutral position
    bool moved = (abs(vx - last_vx) > 100) || (abs(vy - last_vy) > 100);
    
    last_vx = vx;
    last_vy = vy;
    
    return moved;
}

/**
 * Handles the complete admin mode functionality
 */
void handle_admin_mode() {
    // Check for joystick movement to exit admin mode (only if authenticated)
    if (card_scanned_in_admin && check_joystick_movement()) {
        Serial.println("Joystick moved - Exiting admin mode");
        reset_admin_mode();
        update_system_mode(0); // Return to main menu
        return;
    }
    
    // Process serial input for admin commands
    process_admin_serial_input();
    
    // Handle auto-return for admin sub-screens
    handle_admin_auto_return();
}

/**
 * Handles auto-return to admin menu after 2 seconds for sub-screens
 */
void handle_admin_auto_return() {
    if (admin_sub_mode == 2 || admin_sub_mode == 3 || admin_sub_mode == 5) {
        if (admin_sub_screen_start_time == 0) {
            admin_sub_screen_start_time = millis();
        }
        
        if (millis() - admin_sub_screen_start_time > 2000) {
            admin_sub_mode = 1; // Return to main menu
            admin_sub_screen_start_time = 0;
            Serial.println("Returned to admin menu");
            Serial.println("Options: 1=Register Card, 2=Remove Card, 3=Adjust Gas Threshold");
        }
    } else {
        admin_sub_screen_start_time = 0; // Reset timer when not in auto-return screens
    }
}

/**
 * Processes serial input for admin commands
 */
void process_admin_serial_input() {
    if (Serial.available() && card_scanned_in_admin) {
        char input = Serial.read();
        
        // Only process if we have a complete command (newline or carriage return)
        if (input == '\n' || input == '\r') {
            if (user_input.length() > 0) {
                process_admin_command(user_input);
                user_input = "";
            }
        } 
        // Handle backspace
        else if (input == '\b' || input == 127) {
            if (user_input.length() > 0) {
                user_input.remove(user_input.length() - 1);
                Serial.print("\b \b"); // Clear the character visually
            }
        }
        // Add character to input buffer
        else if (isPrintable(input)) {
            user_input += input;
            Serial.print(input); // Echo the character
        }
    }
}

/**
 * Processes complete admin commands
 */
void process_admin_command(String command) {
    command.trim(); // Remove any whitespace
    
    Serial.println(); // New line after command
    
    if (admin_sub_mode == 1) { // Main menu
        if (command == "1") {
            admin_sub_mode = 2; // Register card
            authorized_card_count++;
            Serial.println("Card registered successfully!");
            Serial.print("Authorized cards: ");
            Serial.println(authorized_card_count);
        } else if (command == "2") {
            admin_sub_mode = 3; // Remove card
            if (authorized_card_count > 0) {
                authorized_card_count--;
            }
            Serial.println("Card removed successfully!");
            Serial.print("Authorized cards: ");
            Serial.println(authorized_card_count);
        } else if (command == "3") {
            admin_sub_mode = 4; // Gas threshold
            Serial.println("Enter gas threshold (1000-1500):");
        } else {
            Serial.println("Invalid option! Use 1, 2, or 3");
            Serial.println("Options: 1=Register Card, 2=Remove Card, 3=Adjust Gas Threshold");
        }
    } else if (admin_sub_mode == 4) { // Gas threshold input
        if (command.length() > 0) {
            int new_threshold = command.toInt();
            if (new_threshold >= 1000 && new_threshold <= 1500) {
                gas_ppm_threshold = new_threshold;
                admin_sub_mode = 5; // Confirmation
                Serial.print("Gas threshold set to: ");
                Serial.println(new_threshold);
            } else {
                Serial.println("Invalid threshold! Enter value between 1000-1500:");
            }
        } else {
            Serial.println("No input received. Enter value between 1000-1500:");
        }
    }
}

/**
 * Resets admin mode variables
 */
void reset_admin_mode() {
    admin_mode_active = false;
    card_scanned_in_admin = false;
    admin_sub_mode = 0;
    temp_uid = "";
    user_input = "";
    admin_sub_screen_start_time = 0;
    last_admin_sub_mode = -1; // Reset display state
    last_display_line0 = "";
    last_display_line1 = "";
    Serial.println("Admin mode reset");
}

// --- LCD HELPER FUNCTIONS ---

/**
 * Updates a single LCD line only if the content has changed
 */
void update_lcd_line(int line, const String& content) {
    static String last_lines[2] = {"", ""};
    
    if (content != last_lines[line]) {
        lcd.setCursor(0, line);
        lcd.print("                "); // Clear the line
        lcd.setCursor(0, line);
        lcd.print(content);
        last_lines[line] = content;
    }
}

/**
 * Updates admin mode LCD display without flickering
 */
void update_admin_lcd() {
    String line0 = "";
    String line1 = "";
    
    if (admin_sub_mode == 0) {
        // Screen 1: Scan card for authentication
        line0 = "5: Admin mode   ";
        line1 = card_scanned_in_admin ? "Authenticated!  " : "Scan Auth Card  ";
    } 
    else if (admin_sub_mode == 1) {
        // Screen 2: Main menu after authentication
        line0 = "Admin Menu:     ";
        line1 = "1Reg 2Rem 3Gas  ";
    } 
    else if (admin_sub_mode == 2) {
        // Screen 3: Registration success
        line0 = "Reg Successful! ";
        line1 = "Cards:" + String(authorized_card_count);
        // Pad the rest of line 1
        while (line1.length() < 16) line1 += " ";
    } 
    else if (admin_sub_mode == 3) {
        // Screen 4: Removal success
        line0 = "Card removed!   ";
        line1 = "Cards:" + String(authorized_card_count);
        // Pad the rest of line 1
        while (line1.length() < 16) line1 += " ";
    } 
    else if (admin_sub_mode == 4) {
        // Screen 5: Gas threshold input
        line0 = "Set Gas Thrshld ";
        line1 = "Cur:" + String(gas_ppm_threshold);
        // Pad the rest of line 1
        while (line1.length() < 16) line1 += " ";
    } 
    else if (admin_sub_mode == 5) {
        // Screen 6: Threshold confirmation
        line0 = "Threshold Set!  ";
        line1 = "PPM:" + String(gas_ppm_threshold);
        // Pad the rest of line 1
        while (line1.length() < 16) line1 += " ";
    }
    else {
        // Default case for unexpected admin_sub_mode values
        line0 = "5: Admin Error  ";
        line1 = "SubMode:" + String(admin_sub_mode);
        while (line1.length() < 16) line1 += " ";
    }
    
    // Only update if the content or sub-mode has changed
    if (admin_sub_mode != last_admin_sub_mode || line0 != last_display_line0 || line1 != last_display_line1) {
        update_lcd_line(0, line0);
        update_lcd_line(1, line1);
        
        last_admin_sub_mode = admin_sub_mode;
        last_display_line0 = line0;
        last_display_line1 = line1;
    }
}

// --- 10. LCD DISPLAY & MODE MANAGEMENT ---

/**
 * Clears LCD and sets the new system mode.
 */
void update_system_mode(int new_mode) {
    if (system_mode != new_mode) {
        system_mode = new_mode;
        lcd.clear();
        
        // Reset display state variables
        last_display_line0 = "";
        last_display_line1 = "";
        last_admin_sub_mode = -1;
        
        // Reset status for Mode 3 when entering a different mode or cycling.
        if (system_mode != 3) {
            access_status = "---";
        }
        
        // Reset admin mode when leaving it
        if (system_mode != 5) {
            reset_admin_mode();
        }
        
        // Set default state for Mode 4 when entering it
        if (system_mode == 4) {
            set_door_angle(0); // Default to Closed (0 degrees)
            door_toggle_state = 0; // Closed state
        }
        
        // Reset admin mode when entering it
        if (system_mode == 5) {
            reset_admin_mode(); // Ensure fresh start
            Serial.println("Entered Admin Mode - Scan authorized card");
        }
    }
}

/**
 * Prints the current sensor data and status to the LCD based on the current mode.
 */
void update_lcd() {
    // Use different update strategies for different modes
    if (system_mode == 5) {
        // Admin mode uses optimized display to prevent flickering
        update_admin_lcd();
        return;
    }
    
    // For other modes, use standard display logic
    lcd.setCursor(0, 0); 
    
    // --- MODE 0: Modes Menu ---
    if (system_mode == 0) {
        update_lcd_line(0, "Modes: 1AU 2SEC");
        update_lcd_line(1, "3SCA 4DR 5ADM");
    } 
    
    // --- MODE 1: Auto Climate ---
    else if (system_mode == 1) {
        char line0[17];
        snprintf(line0, 17, "TEM:%dC HUM:%d%%", (int)temperature_c, humidity); 
        update_lcd_line(0, line0);

        char line1[17];
        snprintf(line1, 17, "HI:%.1f PPM:%d", heat_index, (int)mq2_ppm); 
        
        if (mq2_ppm > (float)gas_ppm_threshold) {
            // Add GAS warning without clearing the entire line
            String line1_str = line1;
            if (line1_str.length() <= 12) {
                line1_str += " GAS!";
            }
            update_lcd_line(1, line1_str);
        } else {
            update_lcd_line(1, line1);
        }
    } 
    
    // --- MODE 2: Security Mode ---
    else if (system_mode == 2) {
        update_lcd_line(0, "2: SEC Motion..");
        
        String status_line = alarm_active ? "!! Intruder Spot!" : "Ready..        ";
        update_lcd_line(1, status_line);
    } 
    
    // --- MODE 3: Scan Card/Access Control ---
    else if (system_mode == 3) {
        bool showing_temp_status = !access_status.equals("---") && (millis() - status_display_time < 3000);
        
        if (showing_temp_status) {
            String status_line0 = access_status;
            while (status_line0.length() < 16) status_line0 += " ";
            update_lcd_line(0, status_line0);
            
            String uid_to_display = last_scanned_uid;
            if (uid_to_display.length() > 8) {
                uid_to_display = uid_to_display.substring(0, 8);
            }
            String status_line1 = "RFID: " + uid_to_display;
            while (status_line1.length() < 16) status_line1 += " ";
            update_lcd_line(1, status_line1);
            
        } else {
            update_lcd_line(0, "3: Scan Card:   ");
            
            String display_uid = last_scanned_uid.equals("SCANNING") || last_scanned_uid.equals("---") ? "Present Card" : last_scanned_uid;
            if (display_uid.length() > 16) {
                display_uid = display_uid.substring(0, 16);
            }
            String padded_uid = display_uid;
            while (padded_uid.length() < 16) padded_uid += " ";
            update_lcd_line(1, padded_uid);
            
            access_status = "---";
        }
    }
    
    // --- MODE 4: Door Control ---
    else if (system_mode == 4) {
        adc_select_input(0);
        int vx = adc_read();
        
        char line0[17];
        const char* state_indicator = (digitalRead(PIN_JOYSTICK_SW) == LOW) ? " J-LOCK" : " TOGGLE";
        snprintf(line0, 17, "4: DOOR Angle:%3d%s", current_door_angle, state_indicator);
        update_lcd_line(0, line0);

        char line1[17];
        snprintf(line1, 17, "T:%d VX:%4d", door_toggle_state, vx);
        update_lcd_line(1, line1);
    }
}
