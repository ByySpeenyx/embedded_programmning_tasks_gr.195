#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <TimerOne.h>
#include <EEPROM.h>

const uint8_t TFT_CS = 10, TFT_DC = 8;

const uint8_t BTN_UP = 3, BTN_DOWN = 4, BTN_LEFT = 6,
BTN_RIGHT = 7, PAUSE_PIN = 9, RESTART_PIN = 2, BUZZER_PIN = 5;

const uint8_t CELL_SIZE = 10;
const uint8_t FIELD_X = 10;
const uint8_t FIELD_Y = 42;
const uint8_t FIELD_COLS = 30;
const uint8_t FIELD_ROWS = 18;

const uint16_t MAX_SNAKE_LENGTH = 200;
const uint16_t FOOD_POINTS = 10;

const unsigned long MOVE_INTERVAL = 150;

const uint8_t START_TIME_SECONDS = 90;
const uint8_t FOOD_TIME_BONUS = 5;

Adafruit_ILI9341 tft(TFT_CS, TFT_DC);

enum GameState {
  SPLASH,
  PLAYING,
  PAUSED,
  GAME_OVER
};

enum Direction {
  DIR_UP,
  DIR_DOWN,
  DIR_LEFT,
  DIR_RIGHT,
  DIR_NONE
};

struct Point {
  int8_t x, y;
};

volatile uint16_t survivalSeconds = START_TIME_SECONDS;

volatile bool timerEnabled = false,  timerExpired = false,
timerTick = false, restartRequested = false;

void timerISR() {
  if (timerEnabled && survivalSeconds > 0) {
    survivalSeconds--;
    timerTick = true;

    if (survivalSeconds == 0) {
      timerExpired = true;
      timerEnabled = false;
    }
  }
}

void restartISR() {
  restartRequested = true;
}

class Sound {
private:
  uint8_t pin, mode, phase;
  unsigned long phaseStart;

public:
  Sound(uint8_t p): pin(p), mode(0), phase(0), phaseStart(0) {}

  void begin() {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }

  void eat() {
    mode = 1;
    phaseStart = millis();
    digitalWrite(pin, HIGH);
  }

  void crash() {
    mode = 2;
    phaseStart = millis();
    digitalWrite(pin, HIGH);
  }

  void record() {
    mode = 3;
    phase = 0;
    phaseStart = millis();
    digitalWrite(pin, HIGH);
  }

  void update() {
    unsigned long now = millis();

    if (!mode) return;

    if (mode == 1 && now - phaseStart >= 70) {
      digitalWrite(pin, LOW); mode = 0;
    }
    else if (mode == 2 && now - phaseStart >= 500) {
      digitalWrite(pin, LOW); mode = 0;
    }
    else if (mode == 3 && now - phaseStart >= 100) {
      phase++; phaseStart = now;

      if (phase >= 6) {
        digitalWrite(pin, LOW); mode = 0;
      }
      else {
        digitalWrite(pin, phase % 2 == 0 ? HIGH : LOW);
      }
    }
  }
};

class Input {
private:
  struct ButtonState {
    bool lastReading;
    bool stableState;
    unsigned long lastChange;
  };

  static const unsigned long DEBOUNCE_MS = 50;

  ButtonState buttons[5];

  bool readButton(uint8_t index, uint8_t pin) {
    unsigned long now = millis();
    bool reading = digitalRead(pin);

    if (reading != buttons[index].lastReading) {
      buttons[index].lastChange = now;
      buttons[index].lastReading = reading;
    }

    if (now - buttons[index].lastChange >= DEBOUNCE_MS) {
      buttons[index].stableState = reading;
    }

    return buttons[index].stableState == LOW;
  }

public:
  void begin() {
    const uint8_t pins[5] = {
      BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, PAUSE_PIN
    };

    for (uint8_t i = 0; i < 5; i++) {
      pinMode(pins[i], INPUT_PULLUP);
      buttons[i].lastReading = HIGH;
      buttons[i].stableState = HIGH;
      buttons[i].lastChange = millis();
    }
  }

  Direction readDirection() {
    if (readButton(0, BTN_UP))
      return DIR_UP;

    if (readButton(1, BTN_DOWN))
      return DIR_DOWN;

    if (readButton(2, BTN_LEFT))
      return DIR_LEFT;

    if (readButton(3, BTN_RIGHT))
      return DIR_RIGHT;

    return DIR_NONE;
  }

  bool buttonPressed() {
    static bool wasPressed = false;
    bool pressed = readButton(4, PAUSE_PIN);

    if (pressed && !wasPressed) {
      wasPressed = true;
      return true;
    }

    if (!pressed)
      wasPressed = false;

    return false;
  }
};
class Display {
private:
  Adafruit_ILI9341 &screen;

  uint16_t colorBackground;
  uint16_t colorSnake;
  uint16_t colorFood;

  void drawCell(int x, int y, uint16_t color) {
    screen.fillRect(
      FIELD_X + x * CELL_SIZE + 1,
      FIELD_Y + y * CELL_SIZE + 1,
      CELL_SIZE - 1,
      CELL_SIZE - 1,
      color
    );
  }

public:
  Display(Adafruit_ILI9341 &d) : screen(d) {
    colorBackground = ILI9341_BLACK;
    colorSnake = ILI9341_GREEN;
    colorFood = ILI9341_RED;
  }

  void begin() {
    screen.begin();
    screen.setRotation(1);
    screen.fillScreen(colorBackground);
  }

  void drawSplash() {
    screen.fillScreen(colorBackground);

    screen.setTextColor(ILI9341_GREEN);
    screen.setTextSize(4);
    screen.setCursor(75, 55);
    screen.print("SNAKE");

    screen.setTextSize(2);
    screen.setTextColor(ILI9341_WHITE);
    screen.setCursor(55, 120);
    screen.print("Press PAUSE");

    screen.setCursor(95, 145);
    screen.print("to start");

    screen.setTextSize(1);
    screen.setCursor(85, 205);
    screen.print("Restart button: new game");
  }

  void drawField() {
    screen.fillRect(
      FIELD_X,
      FIELD_Y,
      FIELD_COLS * CELL_SIZE,
      FIELD_ROWS * CELL_SIZE,
      ILI9341_BLACK
    );

    screen.drawRect(
      FIELD_X,
      FIELD_Y,
      FIELD_COLS * CELL_SIZE,
      FIELD_ROWS * CELL_SIZE,
      ILI9341_WHITE
    );
  }

  void drawGame(
    const Point *snake,
    uint16_t length,
    Point food,
    uint16_t score,
    uint16_t best,
    uint16_t seconds
  ) {
    screen.fillScreen(colorBackground);

    screen.setTextSize(2);
    screen.setTextColor(ILI9341_WHITE);

    screen.setCursor(5, 5);
    screen.print("Score:");
    screen.print(score);

    screen.setCursor(170, 5);
    screen.print("Best:");
    screen.print(best);

    screen.setTextSize(1);
    screen.setCursor(5, 27);
    screen.print("Time left: ");
    screen.print(seconds);
    screen.print(" sec");

    drawField();

    drawCell(food.x, food.y, colorFood);

    for (uint16_t i = 0; i < length; i++) {
      drawCell(snake[i].x, snake[i].y, colorSnake);
    }

    if (length > 0) {
      drawCell(snake[0].x, snake[0].y, ILI9341_YELLOW);
    }
  }

  void drawPaused() {
    screen.fillRect(65, 95, 190, 55, ILI9341_BLUE);

    screen.setTextColor(ILI9341_WHITE);
    screen.setTextSize(3);
    screen.setCursor(105, 110);
    screen.print("PAUSED");
  }

  void drawGameOver(uint16_t score, uint16_t best) {
    screen.fillScreen(ILI9341_BLACK);

    screen.setTextColor(ILI9341_RED);
    screen.setTextSize(3);
    screen.setCursor(65, 45);
    screen.print("GAME OVER");

    screen.setTextColor(ILI9341_WHITE);
    screen.setTextSize(2);

    screen.setCursor(75, 110);
    screen.print("Score: ");
    screen.print(score);

    screen.setCursor(75, 145);
    screen.print("Best: ");
    screen.print(best);

    screen.setTextSize(1);
    screen.setCursor(65, 205);
    screen.print("Press Restart to play again");
  }
};

class SnakeGame {
private:
  Point body[MAX_SNAKE_LENGTH];
  uint16_t length, score;
  Point food;
  Direction direction;
  unsigned long lastMoveTime;

  bool isOpposite(Direction a, Direction b) {
    return
      (a == DIR_UP && b == DIR_DOWN) ||
      (a == DIR_DOWN && b == DIR_UP) ||
      (a == DIR_LEFT && b == DIR_RIGHT) ||
      (a == DIR_RIGHT && b == DIR_LEFT);
  }

  bool isOccupied(int x, int y) {
    for (uint16_t i = 0; i < length; i++) {
      if (body[i].x == x && body[i].y == y)
        return true;
    }

    return false;
  }

  bool spawnFood() {
    for (uint16_t i = 0; i < 1000; i++) {
      int x = random(FIELD_COLS);
      int y = random(FIELD_ROWS);

      if (!isOccupied(x, y)) {
        food.x = x;
        food.y = y;
        return true;
      }
    }

    return false;
  }

public:
  SnakeGame(): length(0), score(0),
      direction(DIR_RIGHT), lastMoveTime(0) {}

  void begin() {
    length = 3;
    score = 0;

    int x = random(3, FIELD_COLS - 3);
    int y = random(1, FIELD_ROWS - 1);

    body[0] = {(int8_t)x, (int8_t)y};
    body[1] = {(int8_t)(x - 1), (int8_t)y};
    body[2] = {(int8_t)(x - 2), (int8_t)y};

    direction = DIR_RIGHT;
    lastMoveTime = millis();

    spawnFood();
  }

  void setDirection(Direction d) {
    if (d != DIR_NONE && !isOpposite(direction, d))
      direction = d;
  }

  uint8_t update() {
    unsigned long now = millis();

    if (now - lastMoveTime < MOVE_INTERVAL)
      return 0;

    lastMoveTime = now;

    int newX = body[0].x;
    int newY = body[0].y;

    switch (direction) {
      case DIR_UP: newY--; break;
      case DIR_DOWN: newY++; break;
      case DIR_LEFT: newX--; break;
      case DIR_RIGHT: newX++; break;
      default: break;
    }

    if (
      newX < 0 || newX >= FIELD_COLS ||
      newY < 0 || newY >= FIELD_ROWS
    ) {
      return 2;
    }
    bool ate = (newX == food.x && newY == food.y);
    bool willGrow = ate && length < MAX_SNAKE_LENGTH;
    uint16_t checkLength = willGrow ? length : length - 1;
    for (uint16_t i = 0; i < checkLength; i++) {
          if (body[i].x == newX && body[i].y == newY)
            return 2;
        }    
    if (willGrow)
      length++;

    for (int i = length - 1; i > 0; i--)
      body[i] = body[i - 1];

    body[0].x = newX;
    body[0].y = newY;

    if (ate) {
      score += FOOD_POINTS;
      spawnFood();
      return 1;
    }

    return 0;
  }

  const Point* getBody() {
    return body;
  }

  uint16_t getLength() {
    return length;
  }

  Point getFood() {
    return food;
  }

  uint16_t getScore() {
    return score;
  }
};

Display display(tft);
Input input;
SnakeGame game;
Sound sound(BUZZER_PIN);

GameState state = SPLASH;

uint16_t bestScore = 0;

bool restartPending = false;
unsigned long restartRequestTime = 0;
const unsigned long RESTART_DEBOUNCE = 50;

void startSurvivalTimer() {
  noInterrupts();

  survivalSeconds = START_TIME_SECONDS;
  timerExpired = false;
  timerTick = true;
  timerEnabled = true;

  interrupts();
}

void stopSurvivalTimer() {
  noInterrupts();
  timerEnabled = false;
  interrupts();
}

void addSurvivalTime(uint8_t seconds) {
  noInterrupts();
  survivalSeconds += seconds;
  interrupts();
}

uint16_t getSurvivalTime() {
  noInterrupts();

  uint16_t result = survivalSeconds;

  interrupts();

  return result;
}

bool checkTimerExpired() {
  noInterrupts();

  bool result = timerExpired;
  timerExpired = false;

  interrupts();

  return result;
}

bool consumeTimerTick() {
  noInterrupts();

  bool result = timerTick;
  timerTick = false;

  interrupts();

  return result;
}

void startNewGame() {
  game.begin();
  startSurvivalTimer();

  state = PLAYING;

  display.drawGame(
    game.getBody(),
    game.getLength(),
    game.getFood(),
    game.getScore(),
    bestScore,
    getSurvivalTime()
  );
}

void finishGame() {
  stopSurvivalTimer();

  state = GAME_OVER;

  sound.crash();

  display.drawGameOver(
    game.getScore(),
    bestScore
  );

  Serial.println("GAME OVER");
  Serial.print("Final score: ");
  Serial.println(game.getScore());
}

void handleRestart() {
  bool requested;

  noInterrupts();
  requested = restartRequested;
  restartRequested = false;
  interrupts();

  unsigned long now = millis();

  if (requested) {
    restartPending = true;
    restartRequestTime = now;
  }

  if (!restartPending)
    return;


  if (now - restartRequestTime < RESTART_DEBOUNCE)
    return;

  restartPending = false;

 
  if (digitalRead(RESTART_PIN) == LOW) {
    startNewGame();
    Serial.println("Game restarted");
  }
}
void setup() {
  Serial.begin(9600);

  display.begin();
  input.begin();
  sound.begin();

  pinMode(RESTART_PIN, INPUT_PULLUP);

  randomSeed(analogRead(A2) ^ micros());

  EEPROM.get(0, bestScore);

  if (bestScore == 65535)
    bestScore = 0;

  attachInterrupt(
    digitalPinToInterrupt(RESTART_PIN),
    restartISR,
    FALLING
  );

  Timer1.initialize(1000000);
  Timer1.attachInterrupt(timerISR);

  display.drawSplash();

  Serial.println("SNAKE READY");
  Serial.println("D3 - UP");
  Serial.println("D4 - DOWN");
  Serial.println("D6 - LEFT");
  Serial.println("D7 - RIGHT");
  Serial.println("D9 - START / PAUSE");
  Serial.println("D2 - RESTART");
}

void loop() {
  sound.update();

  handleRestart();

  if (state == PLAYING && checkTimerExpired()) {
    finishGame();
    return;
  }

  bool button = input.buttonPressed();

  if (state == SPLASH) {
    if (button)
      startNewGame();

    return;
  }

  if (state == PAUSED) {
    if (button) {
      state = PLAYING;

      noInterrupts();
      timerEnabled = true;
      interrupts();

      display.drawGame(
        game.getBody(),
        game.getLength(),
        game.getFood(),
        game.getScore(),
        bestScore,
        getSurvivalTime()
      );
    }

    return;
  }

  if (state == GAME_OVER)
    return;

  if (state == PLAYING) {

    if (button) {
      state = PAUSED;

      stopSurvivalTimer();

      display.drawPaused();

      return;
    }

    game.setDirection(input.readDirection());

    uint8_t result = game.update();

    if (result == 2) {
      finishGame();
      return;
    }

    if (result == 1) {
      addSurvivalTime(FOOD_TIME_BONUS);

      uint16_t currentScore = game.getScore();

      if (currentScore > bestScore) {
        bestScore = currentScore;

        EEPROM.put(0, bestScore);

        sound.record();

        Serial.println("NEW RECORD!");
      }
      else {
        sound.eat();
      }

      Serial.print("Score: ");
      Serial.println(currentScore);

      Serial.print("Time left: ");
      Serial.println(getSurvivalTime());
    }

    static unsigned long lastDrawTime = 0;

    if (result != 0 ||
        millis() - lastDrawTime >= MOVE_INTERVAL) {

      lastDrawTime = millis();

      display.drawGame(
        game.getBody(),
        game.getLength(),
        game.getFood(),
        game.getScore(),
        bestScore,
        getSurvivalTime()
      );
    }

    if (consumeTimerTick()) {
      display.drawGame(
        game.getBody(),
        game.getLength(),
        game.getFood(),
        game.getScore(),
        bestScore,
        getSurvivalTime()
      );
    }
  }
}