/*
 * Menu Test - Phase 1: Hardware Validation
 *
 * Tests manual control hardware components:
 * - Two buttons (Start/Pause and Stop) with debouncing
 * - Simultaneous button press detection
 * - Rotary potentiometer with discrete value mapping and hysteresis
 * - LED strip preview
 * - LCD display feedback
 *
 * This sketch validates all hardware before building the menu system.
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <FastLED.h>

// Hardware configuration
#define BAUD_RATE 9600
#define LCD_ADDRESS 0x27
#define LCD_COLS 16
#define LCD_ROWS 2
#define LED_PIN 6
#define NUM_LEDS 60
#define LED_BRIGHTNESS 128
#define PIN_START 2
#define PIN_STOP 3
#define PIN_ROTARY A0
#define DEBOUNCE_DELAY 50
#define BOTH_PRESS_WINDOW 200
#define NUM_COLOR_OPTIONS 8

// Button state tracking
bool lastStartState = HIGH;        // Stable debounced state
bool lastStopState = HIGH;         // Stable debounced state
bool lastStartReading = HIGH;      // Last raw reading
bool lastStopReading = HIGH;       // Last raw reading
unsigned long lastStartDebounceTime = 0;
unsigned long lastStopDebounceTime = 0;
unsigned long lastStartPressTime = 0;
unsigned long lastStopPressTime = 0;

// Rotary state
int currentOption = 0;

// Color presets - stored in PROGMEM to save RAM
const CRGB colorPresets[NUM_COLOR_OPTIONS] PROGMEM = {
  CRGB(255, 0, 0),    // Red
  CRGB(0, 255, 0),    // Green
  CRGB(0, 0, 255),    // Blue
  CRGB(0, 255, 255),  // Cyan
  CRGB(255, 0, 255),  // Magenta
  CRGB(255, 255, 0),  // Yellow
  CRGB(255, 255, 255),// White
  CRGB(0, 0, 0)       // Off
};

// Color names in PROGMEM
const char color0[] PROGMEM = "Red";
const char color1[] PROGMEM = "Green";
const char color2[] PROGMEM = "Blue";
const char color3[] PROGMEM = "Cyan";
const char color4[] PROGMEM = "Magenta";
const char color5[] PROGMEM = "Yellow";
const char color6[] PROGMEM = "White";
const char color7[] PROGMEM = "Off";

const char* const colorNames[NUM_COLOR_OPTIONS] PROGMEM = {
  color0, color1, color2, color3, color4, color5, color6, color7
};

// Hardware objects
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
CRGB leds[NUM_LEDS];

// Test phase tracking
enum TestPhase {
  PHASE_1A_BUTTONS,
  PHASE_1B_SIMULTANEOUS,
  PHASE_1C_ROTARY,
  PHASE_1D_LED_PREVIEW
};

TestPhase currentPhase = PHASE_1A_BUTTONS;

void setup() {
  Serial.begin(BAUD_RATE);
  while (!Serial) {
    ; // Wait for serial port to connect
  }

  // Initialize pins
  pinMode(PIN_START, INPUT_PULLUP);
  pinMode(PIN_STOP, INPUT_PULLUP);
  pinMode(PIN_ROTARY, INPUT);

  // Initialize FastLED
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(LED_BRIGHTNESS);
  FastLED.clear();
  FastLED.show();

  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Menu Test v1.0");
  lcd.setCursor(0, 1);
  lcd.print("Phase 1: HW Test");

  Serial.println(F("Menu Test - Phase 1"));
  Serial.println(F("Phase 1A: Buttons"));

  delay(2000);
  startPhase1A();
}

void loop() {
  // Debug: Print loop execution every 2 seconds
  static unsigned long lastDebugPrint = 0;
  if (millis() - lastDebugPrint > 2000) {
    lastDebugPrint = millis();
    Serial.print("Loop running, current phase: ");
    Serial.println(currentPhase);
  }

  switch (currentPhase) {
    case PHASE_1A_BUTTONS:
      testButtons();
      break;
    case PHASE_1B_SIMULTANEOUS:
      testSimultaneousPress();
      break;
    case PHASE_1C_ROTARY:
      testRotary();
      break;
    case PHASE_1D_LED_PREVIEW:
      testLEDPreview();
      break;
  }
}

// Phase 1a: Test individual button reads with debouncing
void startPhase1A() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("1A: Buttons"));
  lcd.setCursor(0, 1);
  lcd.print(F("Press buttons"));

  Serial.println(F("Phase 1A"));
}

void testButtons() {
  // Debug: Print raw pin states
  static unsigned long lastPinDebug = 0;
  if (millis() - lastPinDebug > 500) {
    lastPinDebug = millis();
    int startRaw = digitalRead(PIN_START);
    int stopRaw = digitalRead(PIN_STOP);
    Serial.print(F("Raw:D2="));
    Serial.print(startRaw);
    Serial.print(F(" D3="));
    Serial.println(stopRaw);
  }

  bool startPressed = readDebouncedButton(PIN_START, lastStartState, lastStartDebounceTime, lastStartReading);
  bool stopPressed = readDebouncedButton(PIN_STOP, lastStopState, lastStopDebounceTime, lastStopReading);

  // Check if both buttons are currently held down (not just pressed this instant)
  bool bothHeld = (digitalRead(PIN_START) == LOW && digitalRead(PIN_STOP) == LOW);

  lcd.setCursor(0, 1);
  lcd.print(F("S:"));
  lcd.print(digitalRead(PIN_START) == LOW ? F("Y") : F("N"));
  lcd.print(F(" P:"));
  lcd.print(digitalRead(PIN_STOP) == LOW ? F("Y") : F("N"));
  lcd.print(F("      "));

  if (startPressed) {
    Serial.println(F("START!"));
  }
  if (stopPressed) {
    Serial.println(F("STOP!"));
  }

  // Advance if both buttons held for 200ms
  static unsigned long bothHeldStart = 0;
  if (bothHeld) {
    if (bothHeldStart == 0) {
      bothHeldStart = millis();
    } else if (millis() - bothHeldStart > 200) {
      Serial.println(F("BOTH HELD! -> Rotary"));
      delay(500);
      currentPhase = PHASE_1C_ROTARY;  // Skip 1B, go straight to rotary test
      startPhase1C();
      bothHeldStart = 0;
    }
  } else {
    bothHeldStart = 0;
  }
}

// Phase 1b: Test simultaneous button press detection
void startPhase1B() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("1B: Both"));
  lcd.setCursor(0, 1);
  lcd.print(F("Press both"));

  Serial.println(F("Phase 1B"));
}

void testSimultaneousPress() {
  bool startPressed = readDebouncedButton(PIN_START, lastStartState, lastStartDebounceTime, lastStartReading);
  bool stopPressed = readDebouncedButton(PIN_STOP, lastStopState, lastStopDebounceTime, lastStopReading);

  if (startPressed) {
    lastStartPressTime = millis();
  }
  if (stopPressed) {
    lastStopPressTime = millis();
  }

  unsigned long timeDiff = abs((long)(lastStartPressTime - lastStopPressTime));
  bool bothPressed = (timeDiff < BOTH_PRESS_WINDOW) &&
                     (lastStartPressTime > 0) &&
                     (lastStopPressTime > 0);

  if (bothPressed) {
    lcd.setCursor(0, 1);
    lcd.print("BOTH PRESSED!   ");
    Serial.println("BOTH BUTTONS PRESSED (within window)");

    delay(1500);
    currentPhase = PHASE_1C_ROTARY;
    startPhase1C();
  } else {
    lcd.setCursor(0, 1);
    lcd.print("Waiting...      ");
  }
}

// Phase 1c: Test rotary potentiometer
void startPhase1C() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("1C: Rotary"));
  lcd.setCursor(0, 1);
  lcd.print(F("Turn dial"));

  Serial.println(F("Phase 1C"));
  Serial.println(F("Press STOP to advance"));

  // Reset button states when entering new phase - set to HIGH (unpressed)
  // so we can detect the next LOW (pressed) transition
  lastStopState = HIGH;
  lastStopDebounceTime = 0;  // Set to 0 so state is already considered stable

  currentOption = mapRotaryToOption(analogRead(PIN_ROTARY), NUM_COLOR_OPTIONS, 0);
}

void testRotary() {
  int rawValue = analogRead(PIN_ROTARY);

  // Debug: Print raw value periodically
  static unsigned long lastRotaryDebug = 0;
  static int lastDebugValue = -1;
  if (millis() - lastRotaryDebug > 500 || abs(rawValue - lastDebugValue) > 50) {
    lastRotaryDebug = millis();
    lastDebugValue = rawValue;
    Serial.print("Rotary raw value (A0): ");
    Serial.println(rawValue);
  }

  int newOption = mapRotaryToOption(rawValue, NUM_COLOR_OPTIONS, currentOption);

  // Only update LCD when value actually changes
  static int lastDisplayedRaw = -1;
  static int lastDisplayedOption = -1;

  if (newOption != currentOption) {
    currentOption = newOption;
    Serial.print(">>> Rotary changed to option ");
    Serial.print(currentOption);
    Serial.print(" (raw: ");
    Serial.print(rawValue);
    Serial.println(") <<<");
  }

  // Update LCD only if values changed significantly
  if (abs(rawValue - lastDisplayedRaw) > 5 || newOption != lastDisplayedOption) {
    lcd.setCursor(0, 1);
    lcd.print("Raw:");
    lcd.print(rawValue);
    lcd.print(" Opt:");
    lcd.print(currentOption);
    lcd.print("    ");  // Extra spaces to clear old digits

    lastDisplayedRaw = rawValue;
    lastDisplayedOption = newOption;
  }

  // Press Stop to advance to LED preview
  bool stopPressed = readDebouncedButton(PIN_STOP, lastStopState, lastStopDebounceTime, lastStopReading);
  if (stopPressed) {
    Serial.println(F("STOP! -> LED Preview"));
    delay(300);
    currentPhase = PHASE_1D_LED_PREVIEW;
    startPhase1D();
  }
}

// Phase 1d: Test LED preview
void startPhase1D() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("1D: LED Preview"));

  Serial.println(F("Phase 1D"));
  Serial.println(F("Turn dial, press STOP when done"));

  // Reset button states when entering new phase - set to HIGH (unpressed)
  // so we can detect the next LOW (pressed) transition
  lastStopState = HIGH;
  lastStopDebounceTime = 0;  // Set to 0 so state is already considered stable

  currentOption = mapRotaryToOption(analogRead(PIN_ROTARY), NUM_COLOR_OPTIONS, 0);
}

void testLEDPreview() {
  int rawValue = analogRead(PIN_ROTARY);
  int newOption = mapRotaryToOption(rawValue, NUM_COLOR_OPTIONS, currentOption);

  if (newOption != currentOption) {
    currentOption = newOption;
    Serial.print(F("Color: "));
    Serial.println(currentOption);

    // Update LEDs with selected color
    fill_solid(leds, NUM_LEDS, colorPresets[currentOption]);
    FastLED.show();
  }

  // Display current selection
  lcd.setCursor(0, 1);
  char buffer[17];
  strcpy_P(buffer, (char*)pgm_read_word(&(colorNames[currentOption])));
  lcd.print(buffer);
  for (int i = strlen(buffer); i < 16; i++) {
    lcd.print(F(" "));
  }

  // Press Stop to complete tests
  bool stopPressed = readDebouncedButton(PIN_STOP, lastStopState, lastStopDebounceTime, lastStopReading);
  if (stopPressed) {
    completeTests();
  }
}

void completeTests() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Tests Complete!"));
  lcd.setCursor(0, 1);
  lcd.print(F("HW Validated"));

  Serial.println(F("COMPLETE!"));

  // Pulse LEDs in success pattern
  for (int i = 0; i < 3; i++) {
    fill_solid(leds, NUM_LEDS, CRGB(0, 255, 0));
    FastLED.show();
    delay(200);
    FastLED.clear();
    FastLED.show();
    delay(200);
  }

  while (true) {
    // Halt - tests complete
  }
}

// Debounced button read
bool readDebouncedButton(int pin, bool &stableState, unsigned long &lastDebounceTime, bool &lastReading) {
  bool reading = digitalRead(pin);
  bool pressed = false;

  // If reading changed from last raw reading, reset debounce timer
  if (reading != lastReading) {
    lastDebounceTime = millis();
    lastReading = reading;  // Update raw reading immediately
    Serial.print(F("Btn"));
    Serial.print(pin);
    Serial.print(F(":"));
    Serial.print(reading);
    Serial.print(F(" stable:"));
    Serial.println(stableState);
  }

  unsigned long elapsed = millis() - lastDebounceTime;

  // Only update stable state after debounce delay
  if (elapsed > DEBOUNCE_DELAY) {
    // Check for HIGH→LOW transition (button pressed)
    if (reading == LOW && stableState == HIGH) {
      pressed = true;
      Serial.print(F("PRESS:"));
      Serial.println(pin);
      stableState = reading;  // Update stable state
    }
    // Also update state for LOW→HIGH transition (button released)
    else if (reading == HIGH && stableState == LOW) {
      stableState = reading;  // Update stable state
      Serial.print(F("Released:"));
      Serial.println(pin);
    }
  }

  return pressed;
}

// Map rotary value to discrete option with hysteresis
int mapRotaryToOption(int rawValue, int numOptions, int currentOption) {
  int optionSize = 1024 / numOptions;
  int hysteresis = optionSize / 4; // 25% overlap to prevent jitter

  int rawOption = rawValue / optionSize;

  // Clamp to valid range
  if (rawOption >= numOptions) rawOption = numOptions - 1;

  // Apply hysteresis: only change if movement is significant
  if (rawOption != currentOption) {
    int threshold;
    if (rawOption > currentOption) {
      // Moving up - require crossing upper threshold
      threshold = (currentOption * optionSize) + optionSize + hysteresis;
      if (rawValue >= threshold) {
        return rawOption;
      }
    } else {
      // Moving down - require crossing lower threshold
      threshold = (currentOption * optionSize) - hysteresis;
      if (rawValue <= threshold) {
        return rawOption;
      }
    }
  }

  return currentOption;
}
