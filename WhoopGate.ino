
uint8_t RED_PIN = PIN_PB2;
uint8_t GREEN_PIN = PIN_PA5;
uint8_t BLUE_PIN = PIN_PB1;
uint8_t WHITE_PIN = PIN_PA4;
uint8_t BUTTON_PIN = PIN_PA2;

unsigned long DEBOUNCE_MS = 50;
unsigned long LONG_PRESS_MS = 500;

unsigned long pressStartedAt = 0;
bool prevButtonState = true;
unsigned long lastButtonChange = 0;
bool longPressDetected = false;

uint16_t raw_brightness = 150;
uint8_t brightness = raw_brightness;
uint16_t BRIGHTNESS_MIN = 10;
uint16_t BRIGHTNESS_MAX = 300; //Actual max is 255, higher so that the brightness sits at this value for a bit
bool brightnessIncreasing = true;

uint8_t num_states = 8;
uint8_t current_state = 7;

uint8_t updateButton() {
  unsigned long now = millis();
  bool rawButtonState = digitalRead(BUTTON_PIN);
  
  if (now - lastButtonChange < DEBOUNCE_MS) {
    return 0; // No change due to debounce
  }

  if (rawButtonState != prevButtonState) {
    lastButtonChange = now;
    prevButtonState = rawButtonState;

    if (!rawButtonState) { // Button pressed
      pressStartedAt = now;
      longPressDetected = false;
    } else { // Button released
      if (!longPressDetected) return 1; // Short press detected
      return 0;
    }
  }
  

  if (!rawButtonState && !longPressDetected && (now - pressStartedAt >= LONG_PRESS_MS)) {
    longPressDetected = true;
    return 2; // Long press detected
  }

  if (!rawButtonState && longPressDetected) return 2;

  return 0; // No change;
  
}

void setup() {
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(WHITE_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

}

void loop() {

  uint8_t btn_state = updateButton();
  if (btn_state == 1) updateState();
  else if (btn_state == 2) cycleBrightness();

  runLEDs();
  delay(10);
}


void updateState() {
  current_state += 1;
  if (current_state == num_states) {
    current_state = 0;
  }
}


void cycleBrightness() {
  if (brightnessIncreasing) {
    raw_brightness += 1;
    if (raw_brightness >= BRIGHTNESS_MAX) {
      raw_brightness = BRIGHTNESS_MAX;
      brightnessIncreasing = false;
    }
  } else {
    raw_brightness -= 1;
    if (raw_brightness <= BRIGHTNESS_MIN) {
      raw_brightness = BRIGHTNESS_MIN;
      brightnessIncreasing = true;
    }
  }

  brightness = (uint8_t)(min(255, raw_brightness));
}

uint8_t scaleBrightness(float v, uint8_t max_brightness) {
  v = min(v, 1.0);
  v = max(v, 0.0);
  return uint8_t(v*float(max_brightness));
}

void setRGB(uint8_t r, uint8_t g, uint8_t b, uint8_t w){
  analogWrite(RED_PIN, r);
  analogWrite(GREEN_PIN, g);
  analogWrite(BLUE_PIN, b);
  analogWrite(WHITE_PIN, w);
}

void setRGB(float r, float g, float b, float w){
  analogWrite(RED_PIN, scaleBrightness(r, brightness));
  analogWrite(GREEN_PIN, scaleBrightness(g, brightness));
  analogWrite(BLUE_PIN, scaleBrightness(b, brightness));
  analogWrite(WHITE_PIN, scaleBrightness(w, brightness));
}


void runLEDs() {
  switch (current_state) {
    case 0:
      setRGB(brightness, 0, 0, 0);
      break;
    case 1:
      setRGB(0, brightness, 0, 0);
      break;
    case 2:
      setRGB(0, 0, brightness, 0);
      break;
    case 3:
      setRGB(0, 0, 0, brightness);
      break;
    case 4:
      runRainbowCycle(7.5);
      break;
    case 5:
      runRainbowCycle(2.5);
      break;
    case 6:
      runRGBCycle(2.5);
      break;
    case 7:
      runChristmas(2);
      break;
    default:
      setRGB(0.0f, 0, 0, 0);
  }
}

void runRainbowCycle(float period) {
  unsigned long t = millis();
  float rate = 6.283 / (1000.0 * period);
  float r = pow(0.5*sin(rate*t + 0) + 0.5, 2);
  float g = pow(0.5*sin(rate*t - 2.5) + 0.5, 2);
  float b = pow(0.5*sin(rate*t - 3.9) + 0.5, 2);

  setRGB(r, g, b, 0);
}

void runRGBCycle(float period) {
  float v = fmodf(float(millis())/1000.0, period) / period;

  if (v < 0.33) setRGB(brightness, 0, 0, 0);
  else if (v < 0.67) setRGB(0, brightness, 0, 0);
  else setRGB(0, 0, brightness, 0);
}

void runChristmas(float period) {
  float v = fmodf(float(millis())/1000.0, period) / period;
  if (v < 0.5) setRGB(brightness, 0, 0, 0);
  else  setRGB(0, brightness, 0, 0);
}
