int button = 9, led = 10;
int brightness = 0;
int fadeAmount = 5;
bool mode = false;

bool lastRead = true, lastStable = true;
unsigned long last_change = 0;


void pressed(){
    bool read = digitalRead(button);
    if(read != lastRead){
        lastRead = read;
        last_change=millis();
    }

    if(millis()-last_change > 30){
        if(read != lastStable) {lastStable=read; if(lastStable == false) {mode = !mode;}}
        
    }
}

uint8_t gammaCorrect(uint8_t value) {
    return (uint16_t)value * value / 255;
}

void setup(){
    pinMode(led, OUTPUT);
    pinMode(button, INPUT_PULLUP);
    Serial.begin(9600);
}

void loop(){
    pressed();
    if(mode == false){
        analogWrite(led, gammaCorrect(brightness));
    }
    else{ analogWrite(led, brightness);}

    brightness += fadeAmount;
    if (brightness <= 0 || brightness >= 255) {
        fadeAmount = -fadeAmount;     
    }
    Serial.print("LastStable: ");
    Serial.println(lastStable);
    Serial.print("Mode: ");
    Serial.println(mode);
    delay(30);
}
