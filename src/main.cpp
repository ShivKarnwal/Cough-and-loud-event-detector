/*
  Cough & Loud-Event Detection - Wokwi / Arduino Uno firmware

  Laptop microphone -> Streamlit app -> RFC2217 serial bridge -> Uno.
  The app sends: MIC,<ADC>\n
  The Uno applies the reading to its LEDs/buzzer and replies:
  millis,analog_value

  The value is an audio-level estimate derived from laptop microphone RMS,
  mapped to the Arduino ADC range 0..1023. It is not a physical voltage
  measurement on A0.
*/

#include <Arduino.h>
#include <stdlib.h>
#include <string.h>

const uint8_t LED_GREEN = 5;
const uint8_t LED_YELLOW = 6;
const uint8_t LED_RED = 7;
const uint8_t BUZZER_PIN = 8;

const int MODERATE_THRESHOLD = 350;
const int LOUD_THRESHOLD = 700;

const unsigned long SAMPLE_INTERVAL_MS = 100;
const unsigned long MIC_TIMEOUT_MS = 2000;

unsigned long lastSample = 0;
unsigned long lastMicCommand = 0;
int microphoneAdc = 0;
bool receivedMicValue = false;

char serialLine[32];
uint8_t serialIndex = 0;

void handleSerialInput() {
  while (Serial.available() > 0) {
    char ch = (char)Serial.read();

    if (ch == '\r') {
      continue;
    }

    if (ch == '\n') {
      serialLine[serialIndex] = '\0';

      if (strncmp(serialLine, "MIC,", 4) == 0) {
        int value = atoi(serialLine + 4);
        microphoneAdc = constrain(value, 0, 1023);
        lastMicCommand = millis();
        receivedMicValue = true;
      }

      serialIndex = 0;
    } else if (serialIndex < sizeof(serialLine) - 1) {
      serialLine[serialIndex++] = ch;
    } else {
      serialIndex = 0;
    }
  }
}

void setup() {
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Serial.begin(9600);
  Serial.setTimeout(5);
  Serial.println("millis,analog_value");
}

void loop() {
  handleSerialInput();

  const unsigned long now = millis();

  if (now - lastSample >= SAMPLE_INTERVAL_MS) {
    lastSample = now;

    // Do not display stale readings if the browser microphone stops sending.
    int soundLevel = 0;
    if (receivedMicValue && (now - lastMicCommand <= MIC_TIMEOUT_MS)) {
      soundLevel = microphoneAdc;
    }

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
