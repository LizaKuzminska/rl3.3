#include <Wire.h>
// Бібліотека для I2C (по ній спілкується BMP280)

#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
// Бібліотеки для роботи з датчиком BMP280

// ---------------- ПІНИ ----------------

#define LED_TIMER 4
// Діод, який блимає кожну секунду (таймер)

#define LED_BUTTON 5
// Діод, який реагує на кнопку

#define BUTTON_PIN 18
// Кнопка


// ---------------- ДАТЧИК ----------------

Adafruit_BMP280 bmp; 
// Створюємо об'єкт датчика температури і тиску


// ---------------- ТАЙМЕР ----------------

hw_timer_t * timer = NULL;
// Об'єкт апаратного таймера

volatile bool timerFlag = false;
// Прапорець: таймер спрацював


// ---------------- КНОПКА ----------------

volatile unsigned long pressStartTime = 0;
// Час, коли кнопку натиснули

volatile unsigned long pressDuration = 0;
// Скільки тримали кнопку

volatile bool buttonReleased = false;
// Прапорець: кнопку відпустили


// ---------------- ISR ТАЙМЕРА ----------------

void IRAM_ATTR onTimer() {
  timerFlag = true;
  // Просто сигналізуємо loop(), що минула 1 секунда
}


// ---------------- ISR КНОПКИ ----------------

void IRAM_ATTR handleButtonInterrupt() {

  int currentState = digitalRead(BUTTON_PIN);
  // Дивимось стан кнопки

  if (currentState == LOW) { 
    // LOW = кнопка натиснута (бо INPUT_PULLUP)

    pressStartTime = millis();
    // Запам'ятовуємо час натискання

  } else { 
    // HIGH = кнопку відпустили

    pressDuration = millis() - pressStartTime;
    // Рахуємо, скільки часу тримали кнопку

    buttonReleased = true;
    // Кажемо loop(), що кнопку відпустили
  }
}


// ---------------- SETUP ----------------

void setup() {

  Serial.begin(115200);

  pinMode(LED_TIMER, OUTPUT);
  pinMode(LED_BUTTON, OUTPUT);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  // Кнопка з підтяжкою:
  // НЕ натиснута → HIGH
  // натиснута → LOW


  // ---------- BMP280 ----------

  if (!bmp.begin(0x76)) { 
    // 0x76 — I2C адреса датчика

    Serial.println("Could not find a valid BMP280 sensor, check wiring!");
    // Якщо датчик не знайдений — помилка
  }


  // ---------- ТАЙМЕР ----------

  timer = timerBegin(0, 80, true); 
  // 0 — номер таймера
  // 80 — дільник: 80 МГц / 80 = 1 МГц
  // тобто 1 тік = 1 мікросекунда

  timerAttachInterrupt(timer, &onTimer, true);
  // прив'язуємо ISR

  timerAlarmWrite(timer, 1000000, true); 
  // 1 000 000 мкс = 1 секунда

  timerAlarmEnable(timer);
  // запускаємо таймер


  // ---------- КНОПКА ----------

  attachInterrupt(
    digitalPinToInterrupt(BUTTON_PIN),
    handleButtonInterrupt,
    CHANGE
  );
  // CHANGE = реагує і на натиск, і на відпуск
}


// ---------------- LOOP ----------------

void loop() {

  // ---------- ТАЙМЕР ----------

  if (timerFlag) {
    timerFlag = false;

    // Зчитуємо дані з BMP280
    float temp = bmp.readTemperature();
    float pres = bmp.readPressure();

    Serial.printf("Temp: %.2f *C, Press: %.2f Pa\n", temp, pres);

    // Мигнути діодом
    digitalWrite(LED_TIMER, HIGH);
    delay(100); 
    digitalWrite(LED_TIMER, LOW);
  }


  // ---------- КНОПКА ----------

  if (buttonReleased) {

    buttonReleased = false;

    if (pressDuration > 50) { 
      // антидребезг (щоб не реагувало на шум)

      Serial.printf("Button held for: %lu ms\n", pressDuration);

      digitalWrite(LED_BUTTON, HIGH);

      delay(pressDuration);
      // світлодіод світиться стільки,
      // скільки ти тримала кнопку

      digitalWrite(LED_BUTTON, LOW);
    }
  }
}
