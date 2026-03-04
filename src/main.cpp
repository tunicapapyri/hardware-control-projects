#include <Arduino.h>
#include <FastLED.h>

#define LED_PIN     8
#define NUM_LEDS    10
#define BRIGHTNESS  50
#define LED_TYPE    WS2812
#define COLOR_ORDER GRB

// 定义按键引脚
#define BUTTON_PIN  6

CRGB leds[NUM_LEDS];

uint8_t gCurrentPatternNumber = 0; 
uint8_t gHue = 0; 

// 按键防抖和状态跟踪变量
bool lastButtonState = HIGH;      // 假设按键按下为低电平，默认上拉为高
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50; // 防抖时间 50ms

// 添加一个计时变量用来限制串口打印的速度，防止刷屏太快
unsigned long lastSerialPrintTime = 0;

void rainbow();
void rainbowWithGlitter();
void confetti();
void sinelon();
void juggle();
void bpm();

typedef void (*SimplePatternList[])();
SimplePatternList gPatterns = { rainbow, rainbowWithGlitter, confetti, sinelon, juggle, bpm };
#define ARRAY_SIZE(A) (sizeof(A) / sizeof((A)[0]))

void setup() {
  // 初始化串口通信，波特率 9600
  Serial.begin(9600);
  Serial.println("System Rebooted. Starting FastLED Demo.");

  delay(1000);
  FastLED.addLeds<LED_TYPE,LED_PIN,COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setBrightness(BRIGHTNESS);
  
  // 配置按键引脚为输入上拉模式（内部接电阻到5V）
  // 这样当按键按下接 GND 时，读到的是 LOW；不按时是 HIGH
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void nextPattern() {
  gCurrentPatternNumber = (gCurrentPatternNumber + 1) % ARRAY_SIZE(gPatterns);
  Serial.print("Switched to pattern: ");
  Serial.println(gCurrentPatternNumber);
}

void loop() {
  // 1. 无阻塞地读取按键状态
  bool reading = digitalRead(BUTTON_PIN);
  
  // ========== 串口调试输出 ==========
  // 每 100 毫秒打印一次当前按键管脚的真实状态
  if (millis() - lastSerialPrintTime >= 100) {
    lastSerialPrintTime = millis();
    Serial.print("RAW Button Pin (D");
    Serial.print(BUTTON_PIN);
    Serial.print(") state: ");
    Serial.println(reading == HIGH ? "HIGH (1) [Not Pressed]" : "LOW (0) [PRESSED!]");
  }
  // ===================================

  // --- 极其稳健的按键防抖逻辑 ---
  // 定义一个静态变量来记住“确认稳定”后的按键状态，初始是高电平（未按下）
  static bool buttonState = HIGH; 
  // 定义一个静态变量记录上次读取的“原始状态”，用来判断是否发生了跳变
  static bool lastReading = HIGH; 
  
  // 如果当前的针脚读数和上次的读数不一样，说明发生了动作（按下、弹起、或者误触抖动）
  if (reading != lastReading) {
    // 只要有任何风吹草动，就重置计时器
    lastDebounceTime = millis(); 
  }
  
  // 如果距离上一次风吹草动已经过去了 debounceDelay（比如 50 毫秒），说明状态稳定了
  if ((millis() - lastDebounceTime) > debounceDelay) {
    
    // 如果这个稳定下来的状态，跟我们系统记录的正式状态不一样：
    if (reading != buttonState) {
      // 那么就把这个新状态采纳为正式状态
      buttonState = reading;
      
      // 只有当新的正式状态是 LOW（代表被按下了），才触发动作
      // 这样就保证了按下去不管按多久，都只会触发一次
      if (buttonState == LOW) {
        nextPattern();
      }
    }
  }
  
  // 记录下这次的原始读数，给下一次循环做比较用
  lastReading = reading;
  // -----------------------------

  // 2. 运行当前的动画帧
  gPatterns[gCurrentPatternNumber]();
  FastLED.show();  
  
  // ================= 替代 FastLED.delay() 的非阻塞刷新 =================
  static unsigned long lastFrameTime = 0;
  // 120 FPS 相当于大约 8 毫秒刷新一帧
  if (millis() - lastFrameTime >= 8) {
      lastFrameTime = millis();
  }
  // =====================================================================

  EVERY_N_MILLISECONDS( 20 ) { gHue++; } 
}


// =========================================================
void rainbow() { fill_rainbow( leds, NUM_LEDS, gHue, 25); }
void addGlitter( fract8 chanceOfGlitter) { if( random8() < chanceOfGlitter) { leds[ random16(NUM_LEDS) ] += CRGB::White; } }
void rainbowWithGlitter() { rainbow(); addGlitter(80); }
void confetti() { fadeToBlackBy( leds, NUM_LEDS, 10); int pos = random16(NUM_LEDS); leds[pos] += CHSV( gHue + random8(64), 200, 255); }
void sinelon() { fadeToBlackBy( leds, NUM_LEDS, 20); int pos = beatsin16( 13, 0, NUM_LEDS-1 ); leds[pos] += CHSV( gHue, 255, 192); }
void juggle() { fadeToBlackBy( leds, NUM_LEDS, 20); uint8_t dothue = 0; for( int i = 0; i < 8; i++) { leds[beatsin16( i+7, 0, NUM_LEDS-1 )] |= CHSV(dothue, 200, 255); dothue += 32; } }
void bpm() { uint8_t BeatsPerMinute = 62; CRGBPalette16 palette = PartyColors_p; uint8_t beat = beatsin8( BeatsPerMinute, 64, 255); for( int i = 0; i < NUM_LEDS; i++) { leds[i] = ColorFromPalette(palette, gHue+(i*2), beat-gHue+(i*10)); } }