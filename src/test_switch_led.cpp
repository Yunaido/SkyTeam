#include <Arduino.h>

// WemosD1 mini: D3=GPIO0 (drive), D4=GPIO2 (sense/switch)
#define PIN_DRIVE D3
#define PIN_SENSE D4

// PWM brightness cycle test: ramp up/down when no switch pressed
static uint8_t pwmVal = 0;
static int8_t  pwmDir = 5;

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("\n--- Switch/LED/Resistor Test ---");
    Serial.println("Circuit: D3 -> R -> LED_anode -> [node] -> LED_cathode");
    Serial.println("         D4 = INPUT_PULLUP sense on [node]");
    Serial.println("         Switch: pad1=GND, pad2=[node]");
    Serial.println("Switch OPEN  -> D4=HIGH, LED breathes via PWM");
    Serial.println("Switch CLOSED -> D4=LOW,  LED on full brightness");

    pinMode(PIN_SENSE, INPUT_PULLUP);
    pinMode(PIN_DRIVE, OUTPUT);
    analogWriteRange(255);
    analogWriteFreq(1000);
}

void loop() {
    bool switchPressed = (digitalRead(PIN_SENSE) == LOW);

    if (switchPressed) {
        // Breathe: ramp PWM up and down
        pwmVal += pwmDir;
        if (pwmVal >= 250) { pwmVal = 250; pwmDir = -5; }
        if (pwmVal <= 0)   { pwmVal = 0;   pwmDir =  5; }
        analogWrite(PIN_DRIVE, pwmVal);

        static uint32_t lastPrint = 0;
        if (millis() - lastPrint > 200) {
            Serial.printf("PRESSED  | LED: pwm=%3d\n", pwmVal);
            lastPrint = millis();
        }
    } else {
        analogWrite(PIN_DRIVE, 0);
        Serial.println("released | LED: OFF");
    }

    delay(20);
}
