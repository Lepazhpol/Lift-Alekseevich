
#include <Arduino.h>
#include <ESP32Servo.h>
#include <esp_arduino_version.h>

// ============================================
// ЛИФТ АЛЕКСЕИЧ
// Firmware v1.1
// ============================================


// ============================================
// 1. НАЗНАЧЕНИЕ GPIO
// ============================================

constexpr int PIN_SERVO   = 18;
constexpr int PIN_LED     = 25;
constexpr int PIN_BUTTON1 = 33;
constexpr int PIN_BUTTON2 = 32;


// ============================================
// 2. НАСТРОЙКИ ДВЕРЕЙ
// ============================================

// Исправленные крайние положения
constexpr int DOOR_OPEN   = 175;
constexpr int DOOR_CLOSED = 5;

// Шаг движения в градусах
constexpr int SERVO_STEP = 1;

// Интервал между шагами в миллисекундах
// Чем больше значение, тем медленнее движение
constexpr uint32_t SERVO_INTERVAL = 10;

// Границы управляющего импульса
constexpr int SERVO_MIN_US = 500;
constexpr int SERVO_MAX_US = 2400;


// ============================================
// 3. НАСТРОЙКИ ОСВЕЩЕНИЯ
// ============================================

// Максимальная яркость: 0–255
constexpr int LED_MAX_BRIGHTNESS = 255;

// Плавность включения и выключения
constexpr int LED_STEP = 3;
constexpr uint32_t LED_INTERVAL = 10;

// Настройки PWM
constexpr int LED_PWM_FREQ = 5000;
constexpr int LED_PWM_BITS = 8;
constexpr int LED_PWM_CHANNEL = 4;


// ============================================
// 4. НАСТРОЙКИ КНОПОК
// ============================================

constexpr uint32_t DEBOUNCE_MS = 30;


// ============================================
// 5. ПЕРЕМЕННЫЕ СОСТОЯНИЯ
// ============================================

Servo doorServo;

int currentAngle = DOOR_OPEN;
int targetAngle  = DOOR_OPEN;

int currentBrightness = 0;
int targetBrightness  = LED_MAX_BRIGHTNESS;

uint32_t lastServoUpdate = 0;
uint32_t lastLedUpdate   = 0;

struct Button {
  int pin;
  bool rawState;
  bool stableState;
  uint32_t lastChange;
};

Button button1 = {
  PIN_BUTTON1, HIGH, HIGH, 0
};

Button button2 = {
  PIN_BUTTON2, HIGH, HIGH, 0
};


// ============================================
// 6. УПРАВЛЕНИЕ PWM ОСВЕЩЕНИЯ
// ============================================

void initLedPWM() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3

  ledcAttachChannel(
    PIN_LED,
    LED_PWM_FREQ,
    LED_PWM_BITS,
    LED_PWM_CHANNEL
  );

#else

  ledcSetup(
    LED_PWM_CHANNEL,
    LED_PWM_FREQ,
    LED_PWM_BITS
  );

  ledcAttachPin(
    PIN_LED,
    LED_PWM_CHANNEL
  );

#endif
}

void writeLedPWM(int brightness) {

  brightness = constrain(brightness, 0, 255);

#if ESP_ARDUINO_VERSION_MAJOR >= 3

  ledcWrite(PIN_LED, brightness);

#else

  ledcWrite(LED_PWM_CHANNEL, brightness);

#endif
}


// ============================================
// 7. ОБРАБОТКА КНОПОК
// ============================================

void initButton(Button &button) {

  pinMode(button.pin, INPUT_PULLUP);

  button.rawState = digitalRead(button.pin);
  button.stableState = button.rawState;
  button.lastChange = millis();
}

bool buttonPressed(Button &button, uint32_t now) {

  bool reading = digitalRead(button.pin);

  // Обнаружение изменения состояния
  if (reading != button.rawState) {

    button.rawState = reading;
    button.lastChange = now;
  }

  // Проверка стабильности сигнала
  if (now - button.lastChange >= DEBOUNCE_MS) {

    if (button.stableState != button.rawState) {

      button.stableState = button.rawState;

      // Реагируем только на нажатие
      if (button.stableState == LOW) {
        return true;
      }
    }
  }

  return false;
}


// ============================================
// 8. ПЕРЕКЛЮЧЕНИЕ ДВЕРЕЙ
// ============================================

void toggleDoors() {

  if (targetAngle == DOOR_OPEN) {

    targetAngle = DOOR_CLOSED;

    Serial.println("DOORS: CLOSING");

  } else {

    targetAngle = DOOR_OPEN;

    Serial.println("DOORS: OPENING");
  }
}


// ============================================
// 9. ПЛАВНОЕ ДВИЖЕНИЕ СЕРВОПРИВОДА
// ============================================

void updateServo(uint32_t now) {

  if (currentAngle == targetAngle) {
    return;
  }

  if (now - lastServoUpdate < SERVO_INTERVAL) {
    return;
  }

  lastServoUpdate = now;

  // Движение в сторону увеличения угла
  if (currentAngle < targetAngle) {

    currentAngle += SERVO_STEP;

    if (currentAngle > targetAngle) {
      currentAngle = targetAngle;
    }

  // Движение в сторону уменьшения угла
  } else {

    currentAngle -= SERVO_STEP;

    if (currentAngle < targetAngle) {
      currentAngle = targetAngle;
    }
  }

  doorServo.write(currentAngle);

  // Достижение целевого угла
  if (currentAngle == targetAngle) {

    if (currentAngle == DOOR_OPEN) {

      Serial.println("DOORS: OPEN TARGET REACHED");

    } else {

      Serial.println("DOORS: CLOSED TARGET REACHED");
    }
  }
}


// ============================================
// 10. ЛОГИКА ОСВЕЩЕНИЯ
// ============================================

void updateLightTarget() {

  // Свет выключается только после достижения
  // программного положения закрытых дверей

  if (currentAngle == DOOR_CLOSED &&
      targetAngle == DOOR_CLOSED) {

    targetBrightness = 0;

  } else {

    targetBrightness = LED_MAX_BRIGHTNESS;
  }
}

void updateLight(uint32_t now) {

  if (currentBrightness == targetBrightness) {
    return;
  }

  if (now - lastLedUpdate < LED_INTERVAL) {
    return;
  }

  lastLedUpdate = now;

  // Плавное включение
  if (currentBrightness < targetBrightness) {

    currentBrightness += LED_STEP;

    if (currentBrightness > targetBrightness) {
      currentBrightness = targetBrightness;
    }

  // Плавное выключение
  } else {

    currentBrightness -= LED_STEP;

    if (currentBrightness < targetBrightness) {
      currentBrightness = targetBrightness;
    }
  }

  writeLedPWM(currentBrightness);
}


// ============================================
// 11. ИНИЦИАЛИЗАЦИЯ
// ============================================

void setup() {

  Serial.begin(115200);

  Serial.println();
  Serial.println("========================");
  Serial.println("LIFT ALEKSEICH v1.1");
  Serial.println("========================");

  // Освещение
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  initLedPWM();
  writeLedPWM(0);

  // Кнопки
  initButton(button1);
  initButton(button2);

  // Сервопривод
  doorServo.setPeriodHertz(50);

  doorServo.attach(
    PIN_SERVO,
    SERVO_MIN_US,
    SERVO_MAX_US
  );

  // При включении питания двери открыты
  currentAngle = DOOR_OPEN;
  targetAngle = DOOR_OPEN;

  doorServo.write(DOOR_OPEN);

  // Плавное включение освещения
  currentBrightness = 0;
  targetBrightness = LED_MAX_BRIGHTNESS;

  Serial.println("DOORS: OPEN COMMAND");
  Serial.println("LIGHT: ON COMMAND");
  Serial.println("SYSTEM READY");
}


// ============================================
// 12. ОСНОВНОЙ ЦИКЛ
// ============================================

void loop() {

  uint32_t now = millis();

  // Независимый опрос обеих кнопок
  bool pressed1 = buttonPressed(button1, now);
  bool pressed2 = buttonPressed(button2, now);

  // Обе кнопки равнозначны
  if (pressed1 || pressed2) {
    toggleDoors();
  }

  // Управление дверями
  updateServo(now);

  // Определение необходимой яркости
  updateLightTarget();

  // Управление освещением
  updateLight(now);
}
