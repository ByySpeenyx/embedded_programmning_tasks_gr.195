//  https://wokwi.com/projects/483297790060841985

const int potPin = A0;

const int redPin = 9;
const int greenPin = 10;
const int bluePin = 11;

const int GREEN_LIMIT = 341;
const int RED_LIMIT = 682;

void setup() {
  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);

  Serial.begin(9600);
}

void loop() {
  int value = analogRead(potPin);

  int red = 0;
  int green = 0;
  int blue = 0;

  if (value <= GREEN_LIMIT) {
    red = map(value, 0, GREEN_LIMIT, 0, 255);
    green = 255;
  }

  else if (value <= RED_LIMIT) {
    red = 255;
    green = map(value, GREEN_LIMIT, RED_LIMIT, 255, 0);
  }

  else {
    red = 255;
    green = 0;
  }

  analogWrite(redPin, red);
  analogWrite(greenPin, green);
  analogWrite(bluePin, blue);

  Serial.print("Potentiometer: ");
  Serial.print(value);
  Serial.print(" | RGB: ");
  Serial.print(red);
  Serial.print(", ");
  Serial.print(green);
  Serial.print(", ");
  Serial.println(blue);

  delay(200);
}
