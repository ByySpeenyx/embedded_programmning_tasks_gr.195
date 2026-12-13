//https://wokwi.com/projects/483296787585325057
const int potPin = A0;
const int ledPin = 9; 

unsigned long lastTime = 0;

void setup() {
  pinMode(ledPin, OUTPUT);
  Serial.begin(9600);
}

void loop() {

  int raw = analogRead(potPin);


  int prep = map(raw, 0, 1023, 0, 255);


  if (raw <= 20) {
    prep = 0;
  }
  else if (raw >= 1003) {
    prep = 255;
  }


  analogWrite(ledPin, prep);


  if (millis() - lastTime >= 200) {
    Serial.print("ADC: ");
    Serial.print(raw);

    Serial.print(" | PWM: ");
    Serial.println(prep);

    lastTime = millis();
  }
}
