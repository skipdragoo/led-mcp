// Minimal test to diagnose Timer1 + FastLED compatibility
#include <FastLED.h>
#include <TimerOne.h>

#define LED_PIN 6
#define NUM_LEDS 60
#define BRIGHTNESS 64

CRGB leds[NUM_LEDS];
volatile bool timeToUpdate = false;

void timerISR() {
  timeToUpdate = true;
}

void setup() {
  Serial.begin(115200);

  // Wait for serial to stabilize
  delay(2000);

  Serial.println("Starting minimal test...");

  // Initialize FastLED
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.show();

  Serial.println("FastLED initialized");

  // Initialize Timer1
  Timer1.initialize(10000);  // 10ms
  Timer1.attachInterrupt(timerISR);

  Serial.println("Timer1 initialized");
  Serial.println("Test running - if you see this repeating, Arduino is bootlooping");
}

void loop() {
  static uint32_t loopCount = 0;
  static unsigned long lastPrint = 0;

  loopCount++;

  // Print status every second
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();
    Serial.print("Loop running OK - count: ");
    Serial.println(loopCount);
    loopCount = 0;
  }

  // Test LED updates
  if (timeToUpdate) {
    timeToUpdate = false;
    static uint8_t hue = 0;
    fill_solid(leds, NUM_LEDS, CHSV(hue++, 255, 100));
    FastLED.show();
  }
}
