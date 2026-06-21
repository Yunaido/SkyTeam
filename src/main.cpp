#include <Arduino.h>
#include <Wire.h>
#include <FastLED.h>
#include <Adafruit_MCP23X17.h>

// Pico pin assignments
#define PIN_TANK       0
#define PIN_ICEBRAKES  1
#define PIN_COCKPIT    2

#define NUM_LEDS_TANK       22
#define NUM_LEDS_ICEBRAKES   5
#define NUM_LEDS_COCKPIT    13

CRGB tankLeds[NUM_LEDS_TANK];
CRGB iceLeds[NUM_LEDS_ICEBRAKES];
CRGB cockpitLeds[NUM_LEDS_COCKPIT];

Adafruit_MCP23X17 mcp1;
Adafruit_MCP23X17 mcp2;
bool mcp1Ok = false;
bool mcp2Ok = false;

// MCP pin numbers (GPA0-7 = 0-7, GPB0-7 = 8-15)
// MCP1 (0x20): GPA0-2 = left switches, GPA3-5 = blue LEDs, GPB0-1 = IceBrakes touch
// MCP2 (0x21): GPA0-3 = right switches, GPA4-7 = yellow LEDs, GPB0-2 = bottom switches, GPB3-5 = red LEDs
const uint8_t BLUE_PINS[]   = {3, 4, 5};
const uint8_t YELLOW_PINS[] = {4, 5, 6, 7};
const uint8_t RED_PINS[]    = {11, 12, 13};

void initI2C() {
    Wire.setSDA(5);
    Wire.setSCL(6);
    Wire.begin();

    Wire.beginTransmission(0x20);
    if (Wire.endTransmission() == 0) {
        mcp1Ok = mcp1.begin_I2C(0x20);
        Serial.println(mcp1Ok ? "MCP1 OK" : "MCP1 init failed");
        if (mcp1Ok) for (uint8_t p : BLUE_PINS) mcp1.pinMode(p, OUTPUT);
    } else {
        Serial.println("MCP1 not found");
    }

    Wire.beginTransmission(0x21);
    if (Wire.endTransmission() == 0) {
        mcp2Ok = mcp2.begin_I2C(0x21);
        Serial.println(mcp2Ok ? "MCP2 OK" : "MCP2 init failed");
        if (mcp2Ok) {
            for (uint8_t p : YELLOW_PINS) mcp2.pinMode(p, OUTPUT);
            for (uint8_t p : RED_PINS)    mcp2.pinMode(p, OUTPUT);
        }
    } else {
        Serial.println("MCP2 not found");
    }
}

void setAllDiscrete(bool on) {
    if (mcp1Ok) for (uint8_t p : BLUE_PINS)   mcp1.digitalWrite(p, on);
    if (mcp2Ok) for (uint8_t p : YELLOW_PINS) mcp2.digitalWrite(p, on);
    if (mcp2Ok) for (uint8_t p : RED_PINS)    mcp2.digitalWrite(p, on);
}

void setup() {
    Serial.begin(115200);

    FastLED.addLeds<WS2812B, PIN_TANK,      GRB>(tankLeds,    NUM_LEDS_TANK);
    FastLED.addLeds<WS2812B, PIN_ICEBRAKES, GRB>(iceLeds,     NUM_LEDS_ICEBRAKES);
    FastLED.addLeds<WS2812B, PIN_COCKPIT,   GRB>(cockpitLeds, NUM_LEDS_COCKPIT);
    FastLED.setBrightness(50);
    FastLED.clear(true);

    Serial.println("--- SkyTeam boot ---");

    // Only attempt I2C if hardware is connected (avoids hang with no pull-ups)
    // Comment this out when MCPs are not wired up
    // initI2C();

    Serial.println("Setup done");
}

void chaseStrip(CRGB* leds, int count, CRGB color, const char* name) {
    Serial.printf("--- %s (%d LEDs) ---\n", name, count);
    for (int i = 0; i < count; i++) {
        fill_solid(leds, count, CRGB::Black);
        leds[i] = color;
        FastLED.show();
        Serial.printf("  %s[%d]\n", name, i);
        delay(300);
    }
    fill_solid(leds, count, CRGB::Black);
    FastLED.show();
}

void chaseDiscrete(Adafruit_MCP23X17& mcp, const uint8_t* pins, int count, const char* name) {
    Serial.printf("--- %s (%d LEDs) ---\n", name, count);
    for (int i = 0; i < count; i++) {
        mcp.digitalWrite(pins[i], HIGH);
        Serial.printf("  %s[%d]\n", name, i);
        delay(400);
        mcp.digitalWrite(pins[i], LOW);
    }
}

void loop() {
    chaseStrip(tankLeds,    NUM_LEDS_TANK,      CRGB::Green, "Tank");
    chaseStrip(iceLeds,     NUM_LEDS_ICEBRAKES, CRGB::Cyan,  "IceBrakes");
    chaseStrip(cockpitLeds, NUM_LEDS_COCKPIT,   CRGB::White, "Cockpit");

    if (mcp1Ok) chaseDiscrete(mcp1, BLUE_PINS,   3, "Blue");
    if (mcp2Ok) chaseDiscrete(mcp2, YELLOW_PINS, 4, "Yellow");
    if (mcp2Ok) chaseDiscrete(mcp2, RED_PINS,    3, "Red");

    if (mcp1Ok || mcp2Ok) {
        Serial.println("--- All ON ---");
        fill_solid(tankLeds,    NUM_LEDS_TANK,      CRGB::Green);
        fill_solid(iceLeds,     NUM_LEDS_ICEBRAKES, CRGB::Cyan);
        fill_solid(cockpitLeds, NUM_LEDS_COCKPIT,   CRGB::White);
        FastLED.show();
        setAllDiscrete(true);
        delay(1000);
        FastLED.clear(true);
        setAllDiscrete(false);
        delay(500);
    }
}
