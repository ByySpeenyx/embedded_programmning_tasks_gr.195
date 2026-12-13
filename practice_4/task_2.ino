const uint8_t RED_PIN   = 9;   
const uint8_t GREEN_PIN = 10;
const uint8_t BLUE_PIN  = 11;

const bool COMMON_ANODE = false;  

const unsigned long PERIOD_MS = 10000;  
const int STEPS = 255;                
const unsigned long stepDelay = PERIOD_MS / (6UL * STEPS);
void setColor(uint8_t r, uint8_t g, uint8_t b) {
  if (COMMON_ANODE) {                 
    r = 255 - r;
    g = 255 - g;
    b = 255 - b;
  }
  analogWrite(RED_PIN,   r);
  analogWrite(GREEN_PIN, g);
  analogWrite(BLUE_PIN,  b);
}

void setup() {
  pinMode(RED_PIN,   OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN,  OUTPUT);
}

void loop() {
  

  for (int i = 0; i < STEPS; i++) { setColor(255,       i,       0);   delay(stepDelay); }
  for (int i = 0; i < STEPS; i++) { setColor(255 - i,   255,     0);   delay(stepDelay); }
  for (int i = 0; i < STEPS; i++) { setColor(0,         255,     i);   delay(stepDelay); }
  for (int i = 0; i < STEPS; i++) { setColor(0,         255 - i, 255); delay(stepDelay); }
  for (int i = 0; i < STEPS; i++) { setColor(i,         0,       255); delay(stepDelay); }
  for (int i = 0; i < STEPS; i++) { setColor(255,       0,       255 - i); delay(stepDelay); }
}
