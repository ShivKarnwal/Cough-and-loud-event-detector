/*
  Cough & Loud-Event Detection - Wokwi / Arduino Uno firmware

  Potentiometer signal -> A0 (simulated analog sound intensity)
  Green LED -> D5
  Yellow LED -> D6
  Red LED -> D7
  Buzzer -> D8

  Serial protocol: millis,analog_value at 9600 baud.
*/
#include <Arduino.h>

const uint8_t SOUND_PIN = A0;
const uint8_t LED_GREEN = 5;
const uint8_t LED_YELLOW = 6;
const uint8_t LED_RED = 7;
const uint8_t BUZZER_PIN = 8;

const int MODERATE_THRESHOLD = 350;
const int LOUD_THRESHOLD = 700;

unsigned long lastSample = 0;
const unsigned long SAMPLE_INTERVAL_MS = 100;

void setup() {
  pinMode(SOUND_PIN, INPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Serial.begin(9600);
  Serial.println("millis,analog_value");
}

void loop() {
  const unsigned long now = millis();

  if (now - lastSample >= SAMPLE_INTERVAL_MS) {
    lastSample = now;
    const int soundLevel = analogRead(SOUND_PIN);

    digitalWrite(LED_GREEN, soundLevel < MODERATE_THRESHOLD);
    digitalWrite(LED_YELLOW,
                 soundLevel >= MODERATE_THRESHOLD &&
                 soundLevel < LOUD_THRESHOLD);
    digitalWrite(LED_RED, soundLevel >= LOUD_THRESHOLD);

    if (soundLevel >= LOUD_THRESHOLD) {
      tone(BUZZER_PIN, 1000, 70);
    } else {
      noTone(BUZZER_PIN);
    }

    Serial.print(now);
    Serial.print(",");
    Serial.println(soundLevel);
  }
}
