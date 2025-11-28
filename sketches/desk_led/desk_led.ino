/*
 * Desk LED Controller
 *
 * Simple serial-controlled LED strip controller
 * Accepts SOLID and OFF commands via serial
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <FastLED.h>

const int BAUD_RATE = 9600;
const int LCD_ADDRESS = 0x27;
const int LCD_COLS = 16;
const int LCD_ROWS = 2;

const int LED_PIN = 6;
const int NUM_LEDS = 60;
const int LED_BRIGHTNESS = 128;

LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
CRGB leds[NUM_LEDS];
char inputBuffer[128];
int inputBufferPos = 0;

bool pulseActive = false;
int pulsePosition = 0;
int pulseDirection = 1;
int pulseTailLength = 5;
int pulseSpeed = 50;
CRGB pulseColor = CRGB(0, 0, 255);
CRGB pulseBackground = CRGB(255, 255, 255);
unsigned long lastPulseUpdate = 0;

enum TimerState {
  TIMER_IDLE,
  TIMER_RUNNING,
  TIMER_PAUSED,
  TIMER_DONE
};

enum TimerStyle {
  STYLE_START,
  STYLE_END,
  STYLE_EDGES,
  STYLE_CENTER
};

enum PomoPhase {
  POMO_NONE,
  POMO_ACTIVE,
  POMO_COOLDOWN
};

TimerState timerState = TIMER_IDLE;
TimerStyle timerStyle = STYLE_START;
unsigned long timerDurationMs = 0;
unsigned long timerStartMillis = 0;
unsigned long elapsedBeforePause = 0;
CRGB timerActiveColor = CRGB(0, 0, 255);
CRGB timerDoneColor = CRGB(0, 255, 0);
unsigned long lastTimerUpdate = 0;
unsigned long lastLcdUpdate = 0;
const int TIMER_UPDATE_MS = 50;
const int LCD_UPDATE_MS = 250;

PomoPhase pomoPhase = POMO_NONE;
unsigned long pomoActiveDurationSec = 0;
unsigned long pomoCooldownDurationSec = 0;
CRGB pomoActiveColor = CRGB(0, 0, 255);
CRGB pomoCooldownColor = CRGB(255, 255, 0);
CRGB pomoBackgroundColor = CRGB(255, 255, 255);

char timerLabel[17] = "";
char pomoActiveLabel[17] = "";
char pomoCooldownLabel[17] = "";
char solidLine1[17] = "";
char solidLine2[17] = "";
char pulseLine1[17] = "";
char pulseLine2[17] = "";

void setup() {
  Serial.begin(BAUD_RATE);
  while (!Serial) {
    ; // Wait for serial port to connect
  }

  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(LED_BRIGHTNESS);
  FastLED.clear();
  FastLED.show();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Desk LED v1.0");
  lcd.setCursor(0, 1);
  lcd.print("Ready...");

  Serial.println("Desk LED Controller v1.0");
  Serial.println("Ready for commands");
  Serial.println("Commands:");
  Serial.println("  SOLID <r> <g> <b> [line1|line2]");
  Serial.println("  PULSE [pulseR pulseG pulseB] [bgR bgG bgB] [tailLength] [speed] [line1|line2]");
  Serial.println("  TIMER START <seconds> <style> <rA> <gA> <bA> <rD> <gD> <bD> [label]");
  Serial.println("  TIMER PAUSE | RESUME | STOP");
  Serial.println("  POMO <style> <activeSec> <cooldownSec> [rA gA bA] [rC gC bC] [rBg gBg bBg] [activeLabel|coolLabel]");
  Serial.println("  OFF");
  Serial.println("---");
}

void loop() {
  // Read serial input
  while (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      if (inputBufferPos > 0) {
        inputBuffer[inputBufferPos] = '\0';
        processCommand(inputBuffer);
        inputBufferPos = 0;
      }
    } else if (inputBufferPos < 127) {
      inputBuffer[inputBufferPos++] = c;
    }
  }

  // Update pulse animation
  if (pulseActive) {
    unsigned long currentMillis = millis();
    if (currentMillis - lastPulseUpdate >= pulseSpeed) {
      lastPulseUpdate = currentMillis;
      updatePulse();
    }
  }

  // Update timer
  if (timerState != TIMER_IDLE) {
    unsigned long currentMillis = millis();

    if (currentMillis - lastTimerUpdate >= TIMER_UPDATE_MS) {
      lastTimerUpdate = currentMillis;
      updateTimer();
      renderTimerLEDs();
    }

    if (currentMillis - lastLcdUpdate >= LCD_UPDATE_MS) {
      lastLcdUpdate = currentMillis;
      updateTimerLCD();
    }
  }
}

void processCommand(char* command) {
  // Trim whitespace
  while (*command == ' ') command++;

  if (*command == '\0') return;

  Serial.print("Received: ");
  Serial.println(command);

  // Parse command and params
  char* params = strchr(command, ' ');
  if (params) {
    *params = '\0';
    params++;
    while (*params == ' ') params++;
  }

  strupr(command);

  // Handle commands
  if (strcmp(command, "SOLID") == 0) {
    handleSolidCommand(params);
  } else if (strcmp(command, "PULSE") == 0) {
    handlePulseCommand(params);
  } else if (strcmp(command, "TIMER") == 0) {
    handleTimerCommand(params);
  } else if (strcmp(command, "POMO") == 0) {
    handlePomoCommand(params);
  } else if (strcmp(command, "OFF") == 0) {
    handleOffCommand();
  } else {
    Serial.print("Unknown command: ");
    Serial.println(command);
  }
}

void handleSolidCommand(char* params) {
  if (!params) return;

  char* token = strtok(params, " ");
  if (!token) {
    Serial.println(F("Error: missing R"));
    return;
  }
  int r = atoi(token);

  token = strtok(NULL, " ");
  if (!token) {
    Serial.println(F("Error: missing G"));
    return;
  }
  int g = atoi(token);

  token = strtok(NULL, " ");
  if (!token) {
    Serial.println(F("Error: missing B"));
    return;
  }
  int b = atoi(token);

  solidLine1[0] = '\0';
  solidLine2[0] = '\0';

  char* remaining = strtok(NULL, "");
  if (remaining) {
    char* pipe = strchr(remaining, '|');
    if (pipe) {
      int len1 = pipe - remaining;
      if (len1 > 16) len1 = 16;
      strncpy(solidLine1, remaining, len1);
      solidLine1[len1] = '\0';

      strncpy(solidLine2, pipe + 1, 16);
      solidLine2[16] = '\0';
    } else {
      strncpy(solidLine1, remaining, 16);
      solidLine1[16] = '\0';
    }
  }

  // Stop any timers or animations
  pulseActive = false;
  timerState = TIMER_IDLE;
  pomoPhase = POMO_NONE;

  lcd.clear();
  lcd.setCursor(0, 0);
  if (solidLine1[0] != '\0') {
    lcd.print(solidLine1);
  } else {
    lcd.print(F("SOLID"));
  }

  lcd.setCursor(0, 1);
  if (solidLine2[0] != '\0') {
    lcd.print(solidLine2);
  }

  fill_solid(leds, NUM_LEDS, CRGB(constrain(r, 0, 255), constrain(g, 0, 255), constrain(b, 0, 255)));
  FastLED.show();
}

void handlePulseCommand(char* params) {
  if (!params) params = (char*)"";

  int pr = 255, pg = 255, pb = 255;
  int bgr = 0, bgg = 0, bgb = 255;
  int tail = 10;
  int speed = 30;
  pulseLine1[0] = '\0';
  pulseLine2[0] = '\0';

  if (*params != '\0') {
    // First, find where label starts (first token with non-digit or pipe)
    char* paramsCopy = strdup(params);
    int labelStartIdx = -1;
    int tokenIdx = 0;
    char* token = strtok(paramsCopy, " ");

    while (token != NULL) {
      bool isNumeric = true;
      for (int i = 0; token[i] != '\0'; i++) {
        if (!isdigit(token[i]) && token[i] != '-') {
          isNumeric = false;
          break;
        }
      }

      if (!isNumeric) {
        labelStartIdx = tokenIdx;
        break;
      }

      tokenIdx++;
      token = strtok(NULL, " ");
    }
    free(paramsCopy);

    // Parse numeric values (up to 8 values)
    int values[8];
    int valueCount = 0;
    int maxValues = (labelStartIdx >= 0) ? labelStartIdx : 8;

    char* token2 = strtok(params, " ");
    while (token2 != NULL && valueCount < maxValues) {
      values[valueCount++] = atoi(token2);
      token2 = strtok(NULL, " ");
    }

    if (valueCount >= 3) {
      pr = values[0];
      pg = values[1];
      pb = values[2];
    }
    if (valueCount >= 6) {
      bgr = values[3];
      bgg = values[4];
      bgb = values[5];
    }
    if (valueCount >= 7) {
      tail = values[6];
    }
    if (valueCount >= 8) {
      speed = values[7];
    }

    // Now parse label if present
    char* remaining = strtok(NULL, "");
    if (remaining) {
      char* pipe = strchr(remaining, '|');
      if (pipe) {
        int len1 = pipe - remaining;
        if (len1 > 16) len1 = 16;
        strncpy(pulseLine1, remaining, len1);
        pulseLine1[len1] = '\0';

        strncpy(pulseLine2, pipe + 1, 16);
        pulseLine2[16] = '\0';
      } else {
        strncpy(pulseLine1, remaining, 16);
        pulseLine1[16] = '\0';
      }
    }
  }

  pulseColor = CRGB(pr, pg, pb);
  pulseBackground = CRGB(bgr, bgg, bgb);
  pulseTailLength = constrain(tail, 1, NUM_LEDS);
  pulseSpeed = constrain(speed, 10, 1000);
  pulsePosition = 0;
  pulseDirection = 1;
  pulseActive = true;

  // Stop any timers
  timerState = TIMER_IDLE;
  pomoPhase = POMO_NONE;

  lcd.clear();
  lcd.setCursor(0, 0);
  if (pulseLine1[0] != '\0') {
    lcd.print(pulseLine1);
  } else {
    lcd.print(F("PULSE"));
  }

  lcd.setCursor(0, 1);
  if (pulseLine2[0] != '\0') {
    lcd.print(pulseLine2);
  } else {
    lcd.print(F("Active"));
  }
}

void handleTimerCommand(char* params) {
  if (!params) return;

  char* subcmd = strtok(params, " ");
  if (!subcmd) return;

  strupr(subcmd);

  if (strcmp(subcmd, "START") == 0) {
    char* rest = strtok(NULL, "");
    if (rest) {
      handleTimerStart(rest);
    }
  } else if (strcmp(subcmd, "PAUSE") == 0) {
    handleTimerPause();
  } else if (strcmp(subcmd, "RESUME") == 0) {
    handleTimerResume();
  } else if (strcmp(subcmd, "STOP") == 0) {
    handleTimerStop();
  }
}

void handleTimerStart(char* params) {
  char* token = strtok(params, " ");
  if (!token) {
    Serial.println(F("Error: missing seconds"));
    return;
  }
  long seconds = atol(token);

  token = strtok(NULL, " ");
  if (!token) {
    Serial.println(F("Error: missing style"));
    return;
  }
  strupr(token);
  if (strcmp(token, "START") == 0) timerStyle = STYLE_START;
  else if (strcmp(token, "END") == 0) timerStyle = STYLE_END;
  else if (strcmp(token, "EDGES") == 0) timerStyle = STYLE_EDGES;
  else if (strcmp(token, "CENTER") == 0) timerStyle = STYLE_CENTER;
  else {
    Serial.println(F("Error: style must be START, END, EDGES, or CENTER"));
    return;
  }

  token = strtok(NULL, " ");
  if (!token) {
    Serial.println(F("Error: missing active color"));
    return;
  }
  int rA = atoi(token);
  token = strtok(NULL, " ");
  if (!token) {
    Serial.println(F("Error: missing active color"));
    return;
  }
  int gA = atoi(token);
  token = strtok(NULL, " ");
  if (!token) {
    Serial.println(F("Error: missing active color"));
    return;
  }
  int bA = atoi(token);

  token = strtok(NULL, " ");
  if (!token) {
    Serial.println(F("Error: missing done color"));
    return;
  }
  int rD = atoi(token);
  token = strtok(NULL, " ");
  if (!token) {
    Serial.println(F("Error: missing done color"));
    return;
  }
  int gD = atoi(token);
  token = strtok(NULL, " ");
  if (!token) {
    Serial.println(F("Error: missing done color"));
    return;
  }
  int bD = atoi(token);

  if (seconds <= 0) {
    Serial.println(F("Error: seconds must be > 0"));
    return;
  }

  timerLabel[0] = '\0';
  char* remaining = strtok(NULL, "");
  if (remaining) {
    strncpy(timerLabel, remaining, 16);
    timerLabel[16] = '\0';
  }
  timerDurationMs = (unsigned long)seconds * 1000UL;
  timerActiveColor = CRGB(constrain(rA, 0, 255), constrain(gA, 0, 255), constrain(bA, 0, 255));
  timerDoneColor = CRGB(constrain(rD, 0, 255), constrain(gD, 0, 255), constrain(bD, 0, 255));
  elapsedBeforePause = 0;
  timerStartMillis = millis();
  timerState = TIMER_RUNNING;
  pulseActive = false;
  pomoPhase = POMO_NONE;

  updateTimerLCD();
}

void handleTimerPause() {
  if (timerState == TIMER_RUNNING) {
    unsigned long now = millis();
    unsigned long elapsed = now - timerStartMillis + elapsedBeforePause;
    if (elapsed > timerDurationMs) elapsed = timerDurationMs;
    elapsedBeforePause = elapsed;
    timerState = TIMER_PAUSED;
    updateTimerLCD();
  }
}

void handleTimerResume() {
  if (timerState == TIMER_PAUSED) {
    timerStartMillis = millis();
    timerState = TIMER_RUNNING;
    updateTimerLCD();
  }
}

void handleTimerStop() {
  timerState = TIMER_IDLE;
  elapsedBeforePause = 0;
  timerDurationMs = 0;
  pomoPhase = POMO_NONE;
  pomoActiveDurationSec = 0;
  pomoCooldownDurationSec = 0;
  FastLED.clear();
  FastLED.show();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("TIMER"));
  lcd.setCursor(0, 1);
  lcd.print(F("Stopped"));
}

void handlePomoCommand(char* params) {
  if (!params) return;

  char* tokens[15];
  int tokenCount = 0;

  char* token = strtok(params, " ");
  while (token != NULL && tokenCount < 15) {
    tokens[tokenCount++] = token;
    token = strtok(NULL, " ");
  }

  if (tokenCount < 3) {
    Serial.println(F("Error: POMO requires style, activeSec, cooldownSec"));
    return;
  }

  // Parse style
  strupr(tokens[0]);
  if (strcmp(tokens[0], "START") == 0) timerStyle = STYLE_START;
  else if (strcmp(tokens[0], "END") == 0) timerStyle = STYLE_END;
  else if (strcmp(tokens[0], "EDGES") == 0) timerStyle = STYLE_EDGES;
  else if (strcmp(tokens[0], "CENTER") == 0) timerStyle = STYLE_CENTER;
  else {
    Serial.println(F("Error: style must be START, END, EDGES, or CENTER"));
    return;
  }

  pomoActiveDurationSec = atol(tokens[1]);
  pomoCooldownDurationSec = atol(tokens[2]);

  if (pomoActiveDurationSec <= 0 || pomoCooldownDurationSec <= 0) {
    Serial.println(F("Error: durations must be > 0"));
    return;
  }

  // Default colors
  pomoActiveColor = CRGB(0, 0, 255);
  pomoCooldownColor = CRGB(255, 255, 0);
  pomoBackgroundColor = CRGB(255, 255, 255);
  pomoActiveLabel[0] = '\0';
  pomoCooldownLabel[0] = '\0';

  // Find where label starts (first token with non-digit or pipe)
  int labelStartIdx = tokenCount;
  for (int i = 3; i < tokenCount; i++) {
    bool isNumeric = true;
    for (int j = 0; tokens[i][j] != '\0'; j++) {
      if (!isdigit(tokens[i][j]) && tokens[i][j] != '-') {
        isNumeric = false;
        break;
      }
    }
    if (!isNumeric) {
      labelStartIdx = i;
      break;
    }
  }

  // Parse colors (up to labelStartIdx)
  int colorValues[9];
  int numColors = labelStartIdx - 3;
  if (numColors > 9) numColors = 9;

  for (int i = 0; i < numColors; i++) {
    colorValues[i] = atoi(tokens[3 + i]);
  }

  if (numColors >= 3) {
    pomoActiveColor = CRGB(constrain(colorValues[0], 0, 255), constrain(colorValues[1], 0, 255), constrain(colorValues[2], 0, 255));
  }
  if (numColors >= 6) {
    pomoCooldownColor = CRGB(constrain(colorValues[3], 0, 255), constrain(colorValues[4], 0, 255), constrain(colorValues[5], 0, 255));
  }
  if (numColors >= 9) {
    pomoBackgroundColor = CRGB(constrain(colorValues[6], 0, 255), constrain(colorValues[7], 0, 255), constrain(colorValues[8], 0, 255));
  }

  // Parse label (from labelStartIdx onwards)
  if (labelStartIdx < tokenCount) {
    char labelBuf[50] = "";
    for (int i = labelStartIdx; i < tokenCount; i++) {
      if (i > labelStartIdx) strcat(labelBuf, " ");
      strcat(labelBuf, tokens[i]);
    }

    char* pipe = strchr(labelBuf, '|');
    if (pipe) {
      int len1 = pipe - labelBuf;
      if (len1 > 16) len1 = 16;
      strncpy(pomoActiveLabel, labelBuf, len1);
      pomoActiveLabel[len1] = '\0';

      strncpy(pomoCooldownLabel, pipe + 1, 16);
      pomoCooldownLabel[16] = '\0';
    } else {
      strncpy(pomoActiveLabel, labelBuf, 16);
      pomoActiveLabel[16] = '\0';
    }
  }

  pomoPhase = POMO_ACTIVE;
  timerDurationMs = pomoActiveDurationSec * 1000UL;
  timerActiveColor = pomoBackgroundColor;
  timerDoneColor = pomoActiveColor;
  elapsedBeforePause = 0;
  timerStartMillis = millis();
  timerState = TIMER_RUNNING;
  pulseActive = false;

  updateTimerLCD();
}

void handleOffCommand() {
  pulseActive = false;
  timerState = TIMER_IDLE;
  pomoPhase = POMO_NONE;
  pomoActiveDurationSec = 0;
  pomoCooldownDurationSec = 0;
  FastLED.clear();
  FastLED.show();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("OFF"));
}

void updatePulse() {
  fill_solid(leds, NUM_LEDS, pulseBackground);

  for (int i = 0; i < pulseTailLength; i++) {
    int ledIndex = pulsePosition - i;
    if (ledIndex >= 0 && ledIndex < NUM_LEDS) {
      float blendFactor = 1.0 - ((float)i / pulseTailLength);

      CRGB blendedColor;
      blendedColor.r = (pulseColor.r * blendFactor) + (pulseBackground.r * (1.0 - blendFactor));
      blendedColor.g = (pulseColor.g * blendFactor) + (pulseBackground.g * (1.0 - blendFactor));
      blendedColor.b = (pulseColor.b * blendFactor) + (pulseBackground.b * (1.0 - blendFactor));

      leds[ledIndex] = blendedColor;
    }
  }

  FastLED.show();

  pulsePosition += pulseDirection;

  if (pulsePosition >= NUM_LEDS) {
    pulsePosition = NUM_LEDS - 1;
    pulseDirection = -1;
  } else if (pulsePosition < 0) {
    pulsePosition = 0;
    pulseDirection = 1;
  }
}

void updateTimer() {
  if (timerState == TIMER_RUNNING) {
    unsigned long now = millis();
    unsigned long elapsed = now - timerStartMillis + elapsedBeforePause;
    if (elapsed >= timerDurationMs) {
      elapsedBeforePause = timerDurationMs;

      if (pomoPhase == POMO_ACTIVE) {
        pomoPhase = POMO_COOLDOWN;
        timerDurationMs = pomoCooldownDurationSec * 1000UL;
        timerActiveColor = pomoBackgroundColor;
        timerDoneColor = pomoCooldownColor;
        elapsedBeforePause = 0;
        timerStartMillis = millis();
        timerState = TIMER_RUNNING;
        Serial.println("POMO COOLDOWN STARTED");
      } else if (pomoPhase == POMO_COOLDOWN) {
        pomoPhase = POMO_NONE;
        timerState = TIMER_DONE;
        Serial.println("POMO DONE");
      } else {
        timerState = TIMER_DONE;
        Serial.println("TIMER DONE");
      }
    }
  }
}

float getTimerFractionDone() {
  if (timerState == TIMER_IDLE || timerDurationMs == 0) return 0.0f;

  unsigned long elapsed = elapsedBeforePause;
  if (timerState == TIMER_RUNNING) {
    unsigned long now = millis();
    elapsed = now - timerStartMillis + elapsedBeforePause;
  }
  if (elapsed > timerDurationMs) elapsed = timerDurationMs;

  return (float)elapsed / (float)timerDurationMs;
}

unsigned long getTimeRemainingMs() {
  if (timerState == TIMER_IDLE || timerDurationMs == 0) return 0;

  unsigned long elapsed = elapsedBeforePause;
  if (timerState == TIMER_RUNNING) {
    unsigned long now = millis();
    elapsed = now - timerStartMillis + elapsedBeforePause;
  }
  if (elapsed > timerDurationMs) elapsed = timerDurationMs;

  return timerDurationMs - elapsed;
}

void renderTimerLEDs() {
  if (timerState == TIMER_IDLE) {
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();
    return;
  }

  if (timerState == TIMER_DONE) {
    fill_solid(leds, NUM_LEDS, timerDoneColor);
    FastLED.show();
    return;
  }

  float frac = getTimerFractionDone();
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;

  int ledsDone = (int)(frac * NUM_LEDS);
  if (ledsDone < 0) ledsDone = 0;
  if (ledsDone > NUM_LEDS) ledsDone = NUM_LEDS;

  fill_solid(leds, NUM_LEDS, timerActiveColor);

  switch (timerStyle) {
    case STYLE_START:
      for (int i = 0; i < ledsDone; i++) {
        leds[i] = timerDoneColor;
      }
      break;

    case STYLE_END:
      for (int i = 0; i < ledsDone; i++) {
        int idx = NUM_LEDS - 1 - i;
        if (idx >= 0 && idx < NUM_LEDS) {
          leds[idx] = timerDoneColor;
        }
      }
      break;

    case STYLE_EDGES: {
      int perSide = ledsDone / 2;
      for (int i = 0; i < perSide; i++) {
        int leftIdx  = i;
        int rightIdx = NUM_LEDS - 1 - i;
        if (leftIdx >= 0 && leftIdx < NUM_LEDS)   leds[leftIdx] = timerDoneColor;
        if (rightIdx >= 0 && rightIdx < NUM_LEDS) leds[rightIdx] = timerDoneColor;
      }
      break;
    }

    case STYLE_CENTER: {
      int centerLeft  = (NUM_LEDS - 1) / 2;
      int centerRight = NUM_LEDS / 2;
      int radius = ledsDone / 2;
      for (int r = 0; r <= radius; r++) {
        int leftIdx  = centerLeft - r;
        int rightIdx = centerRight + r;
        if (leftIdx >= 0 && leftIdx < NUM_LEDS)   leds[leftIdx] = timerDoneColor;
        if (rightIdx >= 0 && rightIdx < NUM_LEDS) leds[rightIdx] = timerDoneColor;
      }
      break;
    }
  }

  FastLED.show();
}

void updateTimerLCD() {
  unsigned long remainingMs = getTimeRemainingMs();
  int minutes = remainingMs / 60000;
  int seconds = (remainingMs % 60000) / 1000;

  lcd.clear();
  lcd.setCursor(0, 0);

  if (timerState == TIMER_DONE) {
    if (pomoPhase == POMO_NONE && (pomoActiveDurationSec > 0 || pomoCooldownDurationSec > 0)) {
      lcd.print("POMO DONE!");
    } else {
      lcd.print("TIMER DONE!");
    }
  } else {
    if (pomoPhase == POMO_ACTIVE) {
      if (pomoActiveLabel[0] != '\0') {
        lcd.print(pomoActiveLabel);
      } else {
        lcd.print("POMO ACTIVE");
      }
    } else if (pomoPhase == POMO_COOLDOWN) {
      if (pomoCooldownLabel[0] != '\0') {
        lcd.print(pomoCooldownLabel);
      } else {
        lcd.print("POMO COOL");
      }
    } else {
      if (timerLabel[0] != '\0') {
        lcd.print(timerLabel);
      } else {
        lcd.print("TIMER ");
        if (timerState == TIMER_PAUSED) {
          lcd.print("PAUSED");
        } else {
          lcd.print("RUN");
        }
      }
    }
  }

  lcd.setCursor(0, 1);
  if (minutes < 10) lcd.print("0");
  lcd.print(minutes);
  lcd.print(":");
  if (seconds < 10) lcd.print("0");
  lcd.print(seconds);
}

bool parseRGB(String params, int &r, int &g, int &b) {
  // Parse space-separated RGB values
  int idx1 = params.indexOf(' ');
  if (idx1 == -1) return false;

  int idx2 = params.indexOf(' ', idx1 + 1);
  if (idx2 == -1) return false;

  String rStr = params.substring(0, idx1);
  String gStr = params.substring(idx1 + 1, idx2);
  String bStr = params.substring(idx2 + 1);

  r = rStr.toInt();
  g = gStr.toInt();
  b = bStr.toInt();

  // Validate range
  if (r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255) {
    return false;
  }

  return true;
}
