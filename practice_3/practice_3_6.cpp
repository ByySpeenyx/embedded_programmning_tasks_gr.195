#include <Arduino.h>

int detector = 7;
int green = 8;
int red = 9;

bool lastStable = HIGH;
bool lastRead = HIGH;
unsigned long debounce = 10;
unsigned long lastChange = 0;

unsigned long incline_timing = 300;
bool serial_printed = false;

bool vibLastRead = HIGH;
unsigned long windowStart = 0;
uint8_t oscillation_counter = 0;

bool isVibrating = false;
unsigned long redStart = 0;
unsigned long red_timing = 2000;
unsigned long lastBlink = 0;
bool redState = false;

void incline(bool read) {
  unsigned long currentMillis = millis();

  if (read != lastRead) {
    lastRead = read;
    lastChange = currentMillis;
  }

  if (currentMillis - lastChange >= debounce) {
    if (lastStable != lastRead) {
      lastStable = lastRead;
      if (lastStable == HIGH) {
        digitalWrite(green, LOW);
        serial_printed = false;
      }
    }
  }

  if (lastStable == LOW && (currentMillis - lastChange >= incline_timing)) {
    digitalWrite(green, HIGH);
    if (!serial_printed) {
      Serial.println("Incline detected!");
      serial_printed = true;
    }
  }
}

void vibration(bool read) {
  if (read != vibLastRead) {
    vibLastRead = read;
    if (windowStart == 0) {
      windowStart = millis();
    }
    oscillation_counter++;
  }

  if (windowStart != 0 && millis() - windowStart >= 1000) {
    if (oscillation_counter >= 5) {
      Serial.print("Vibration detected! Count: ");
      Serial.println(oscillation_counter);
      isVibrating = true;
      redStart = millis();
    }
    windowStart = 0;
    oscillation_counter = 0;
  }

  if (isVibrating) {
    if (millis() - lastBlink >= 200) {
      lastBlink = millis();
      redState = !redState;
      digitalWrite(red, redState ? HIGH : LOW);
    }

    if (millis() - redStart >= red_timing) {
      isVibrating = false;
      digitalWrite(red, LOW);
      redState = false;
    }
  }
}

void setup() {
  pinMode(green, OUTPUT);
  pinMode(red, OUTPUT);
  pinMode(detector, INPUT_PULLUP);
  Serial.begin(9600);
}

void loop() {
  bool read = digitalRead(detector);
  incline(read);
  vibration(read);
}