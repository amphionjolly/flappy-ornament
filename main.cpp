#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_NeoPixel.h>

// proof of learning
// the hash incl means like import in python. Arduino.h and others are the libraries that are imported.

constexpr int LED_PIN=4;
constexpr int LED_COUNT=6;
constexpr int BUZZER_PIN=5;
constexpr int SDA_PIN=8;
constexpr int SCL_PIN=9;
constexpr int BTN_FLAP=6;
constexpr int  BTN_MODE=7;
constexpr int BTN_RESET=0;
constexpr int SCREEN_W=128;
constexpr int SCREEN_H=64;
constexpr int OLED_ADDR=0x3C;  //address
//all the above are defining pins and  constant, similar to defining variables in python

Preferences prefs;
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
//preferences is an esp32 library thatallows u to store data in flash memory whcih is non volatile

enum AppMode { MODE_GAME, MODE_ORNAMENT };
enum GameState { GAME_TITLE, GAME_PLAYING, GAME_OVER };
//enums r user defined data types

AppMode mode = MODE_GAME;
GameState gameState = GAME_TITLE;
//these are initializing the previous enums to default values

bool soundEnabled = true;
int score = 0;
int bestScore = 0;
//initializing variables to default values

// Santa physics
float santaY = 28.0f;
float santaVy = 0.0f;
constexpr float GRAVITY = 0.28f;
constexpr float FLAP_IMPULSE = -3.8f;
//defining physics of santa in flappy santa, the gravity, and flap velocity 

// Pipe / chimney obstacles
int pipeX = SCREEN_W;
int gapY = 24;
constexpr int PIPE_W = 14;
constexpr int GAP_H = 22;
//defining pipe and its gap, width, height and positions

// Button debounce state
bool lastFlap = true, lastMode = true, lastReset = true;
uint32_t lastDebounce = 0;
uint32_t lastFrame = 0;
uint32_t lastLedTick = 0;
uint16_t ledPhase = 0;
//defining if buttons r pressed or not and the last press record and led phase for the chaser

void loadPrefs() {
  prefs.begin("flappysanta", true); // read-only on boot
  bestScore = prefs.getInt("best", 0);
  soundEnabled = prefs.getBool("sfx", true);
  prefs.end();
}

void saveBestScore(int value) {
  prefs.begin("flappysanta", false);
  prefs.putInt("best", value);
  prefs.end();
}

void saveSoundEnabled(bool enabled) {
  prefs.begin("flappysanta", false);
  prefs.putBool("sfx", enabled);
  prefs.end();
}

void toneSafe(int freq, int ms) {
  if (!soundEnabled) return;
  tone(BUZZER_PIN, freq, ms);
}

void setAllLeds(uint32_t color) {
  for (int i = 0; i < LED_COUNT; i++) strip.setPixelColor(i, color);
  strip.show();
}

void flashScoreLeds() {
  for (int i = 0; i < LED_COUNT; i++) {
    strip.setPixelColor(i, (i % 2 == 0) ? strip.Color(255, 0, 0) : strip.Color(0, 255, 0));
  }
  strip.show();
}

void updateOrnamentLeds() {
  if (millis() - lastLedTick < 80) return;
  lastLedTick = millis();
  ledPhase++;

  for (int i = 0; i < LED_COUNT; i++) {
    uint8_t wave = sin8((ledPhase * 6 + i * 42) & 0xFF);
    if (i % 2 == 0) {
      strip.setPixelColor(i, strip.Color(wave, wave / 8, 0));
    } else {
      strip.setPixelColor(i, strip.Color(0, wave, wave / 4));
    }
  }
  strip.show();
}

void resetGame() {
  santaY = 28.0f;
  santaVy = 0.0f;
  pipeX = SCREEN_W;
  gapY = random(10, SCREEN_H - GAP_H - 10);
  score = 0;
  gameState = GAME_PLAYING;
  setAllLeds(strip.Color(0, 120, 40));
  toneSafe(880, 70);
}

void drawSanta(int x, int y) {
  display.fillRect(x, y, 7, 5, SSD1306_WHITE);
  display.fillTriangle(x, y, x + 3, y - 4, x + 6, y, SSD1306_WHITE);
  display.fillCircle(x + 7, y - 2, 1, SSD1306_WHITE);
}

void renderGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  if (gameState == GAME_TITLE) {
    display.setCursor(18, 10);
    display.println(F("FLAPPY SANTA"));
    display.setCursor(10, 28);
    display.println(F("Press FLAP to fly"));
    display.setCursor(10, 44);
    display.printf("BEST: %d  SFX:%s", bestScore, soundEnabled ? "ON" : "OFF");
  } else if (gameState == GAME_PLAYING) {
    display.fillRect(pipeX, 0, PIPE_W, gapY, SSD1306_WHITE);
    display.fillRect(pipeX, gapY + GAP_H, PIPE_W, SCREEN_H - (gapY + GAP_H), SSD1306_WHITE);
    drawSanta(22, (int)santaY);
    display.setCursor(2, 2);
    display.printf("%d", score);
  } else {
    display.setCursor(24, 12);
    display.println(F("HO-HO-OOPS!"));
    display.setCursor(24, 28);
    display.printf("SCORE: %d", score);
    display.setCursor(24, 40);
    display.printf("BEST:  %d", bestScore);
    display.setCursor(12, 54);
    display.println(F("FLAP/RST to retry"));
  }

  display.display();
}

void stepGame() {
  if (gameState != GAME_PLAYING) return;

  santaVy += GRAVITY;
  santaY += santaVy;
  pipeX -= 2;

  if (pipeX < -PIPE_W) {
    pipeX = SCREEN_W;
    gapY = random(8, SCREEN_H - GAP_H - 8);
    score++;
    if (score > bestScore) {
      bestScore = score;
      saveBestScore(bestScore);
      Serial.printf("NEW_BEST:%d\n", bestScore);
    }
    flashScoreLeds();
    toneSafe(1175, 65);
  }

  bool hitCeiling = santaY < 2;
  bool hitFloor   = santaY > (SCREEN_H - 8);
  bool inPipeX    = (pipeX < 29) && ((pipeX + PIPE_W) > 22);
  bool hitPipe    = inPipeX && ((santaY < gapY) || ((santaY + 6) > (gapY + GAP_H)));

  if (hitCeiling || hitFloor || hitPipe) {
    gameState = GAME_OVER;
    setAllLeds(strip.Color(220, 0, 0));
    toneSafe(240, 180);
    delay(190);
    toneSafe(160, 260);
  }
}

void setup() {
  Serial.begin(115200);
  loadPrefs();

  pinMode(BTN_FLAP, INPUT_PULLUP);
  pinMode(BTN_MODE, INPUT_PULLUP);
  pinMode(BTN_RESET, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("OLED init failed"));
  }
  display.clearDisplay();
  display.display();

  strip.begin();
  strip.setBrightness(90);
  setAllLeds(strip.Color(0, 150, 50));

  randomSeed(esp_random());
  renderGame();
}

void loop() {
  uint32_t now = millis();
  bool flap  = digitalRead(BTN_FLAP);
  bool mBtn  = digitalRead(BTN_MODE);
  bool rBtn  = digitalRead(BTN_RESET);

  if (now - lastDebounce > 35) {
    if (lastMode && !mBtn) {
      lastDebounce = now;
      mode = (mode == MODE_GAME) ? MODE_ORNAMENT : MODE_GAME;
      toneSafe(mode == MODE_GAME ? 700 : 520, 60);
      if (mode == MODE_ORNAMENT) {
        display.clearDisplay();
        display.setCursor(14, 28);
        display.println(F("XMAS ORNAMENT MODE"));
        display.display();
      }
    }

    if (lastReset && !rBtn) {
      lastDebounce = now;
      if (mode == MODE_GAME) {
        resetGame();
      } else {
        soundEnabled = !soundEnabled;
        saveSoundEnabled(soundEnabled);
      }
    }

    if (lastFlap && !flap) {
      lastDebounce = now;
      if (mode == MODE_GAME) {
        if (gameState == GAME_TITLE || gameState == GAME_OVER) {
          resetGame();
        } else {
          santaVy = FLAP_IMPULSE;
          setAllLeds(strip.Color(255, 210, 60));
          toneSafe(980, 35);
        }
      } else {
        soundEnabled = !soundEnabled;
        saveSoundEnabled(soundEnabled);
        toneSafe(soundEnabled ? 1046 : 330, 50);
      }
    }
  }
  lastFlap = flap;
  lastMode = mBtn;
  lastReset = rBtn;

  if (mode == MODE_ORNAMENT) {
    updateOrnamentLeds();
    return;
  }

  if (now - lastFrame >= 33) {
    lastFrame = now;
    stepGame();
    renderGame();
  }
}


//all the void functions r like functions in python
//here all of it (all above code) is the main code for flappy santa, and led behaviour accordingly
