#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// =====================================================
// PWM METER FROM MOIZ
// ESP32 + SSD1306 OLED
// =====================================================

// ---------------- PIN SETTINGS ----------------

#define PWM_PIN     18

#define OLED_SDA    21
#define OLED_SCL    22

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64

#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// =====================================================
// PWM measurement
// =====================================================

volatile uint32_t riseTime = 0;
volatile uint32_t previousRiseTime = 0;

volatile uint32_t measuredPeriod = 0;
volatile uint32_t measuredHigh = 0;

volatile bool signalSeen = false;

// =====================================================
// Interrupt
// =====================================================

void IRAM_ATTR pwmISR()
{
  uint32_t now = micros();

  bool state = digitalRead(PWM_PIN);

  if (state)
  {
    // -----------------------------
    // Rising edge
    // -----------------------------

    if (previousRiseTime != 0)
    {
      measuredPeriod = now - previousRiseTime;
    }

    previousRiseTime = now;
    riseTime = now;

    signalSeen = true;
  }
  else
  {
    // -----------------------------
    // Falling edge
    // -----------------------------

    if (riseTime != 0)
    {
      measuredHigh = now - riseTime;
    }
  }
}

// =====================================================
// Format frequency
// =====================================================

void printFrequencyOLED(float frequency)
{
  display.setCursor(58, 16);

  if (frequency >= 1000000.0)
  {
    display.print(frequency / 1000000.0, 2);
    display.print(" MHz");
  }
  else if (frequency >= 1000.0)
  {
    display.print(frequency / 1000.0, 2);
    display.print(" kHz");
  }
  else
  {
    display.print(frequency, 1);
    display.print(" Hz");
  }
}

// =====================================================
// Setup
// =====================================================

void setup()
{
  Serial.begin(115200);

  // -----------------------------
  // PWM input
  // -----------------------------

  pinMode(PWM_PIN, INPUT);

  attachInterrupt(
    digitalPinToInterrupt(PWM_PIN),
    pwmISR,
    CHANGE
  );

  // -----------------------------
  // OLED
  // -----------------------------

  Wire.begin(
    OLED_SDA,
    OLED_SCL
  );

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDRESS))
  {
    Serial.println("OLED not found!");

    while (1)
    {
      delay(1000);
    }
  }

  // -----------------------------
  // OLED startup
  // -----------------------------

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("PWM METER From MOIZ");

  display.println("--------------------");

  display.setCursor(0, 20);
  display.println("Waiting for PWM...");

  display.display();

  Serial.println();
  Serial.println("==============================");
  Serial.println("     PWM METER From MOIZ");
  Serial.println("==============================");
  Serial.println("PWM INPUT : GPIO18");
  Serial.println("OLED SDA  : GPIO21");
  Serial.println("OLED SCL  : GPIO22");
  Serial.println();
}

// =====================================================
// Loop
// =====================================================

void loop()
{
  static uint32_t lastDisplay = 0;

  if (millis() - lastDisplay < 300)
  {
    return;
  }

  lastDisplay = millis();

  // ---------------------------------------------
  // Copy measured values safely
  // ---------------------------------------------

  noInterrupts();

  uint32_t period = measuredPeriod;
  uint32_t high = measuredHigh;
  uint32_t lastRise = previousRiseTime;

  interrupts();

  // ---------------------------------------------
  // Check signal timeout
  // ---------------------------------------------

  uint32_t nowMicros = micros();

  bool signalOK = false;

  if (lastRise != 0)
  {
    if ((nowMicros - lastRise) < 500000)
    {
      signalOK = true;
    }
  }

  // ---------------------------------------------
  // Calculate frequency
  // ---------------------------------------------

  float frequency = 0.0;

  if (period > 0)
  {
    frequency =
      1000000.0 / (float)period;
  }

  // ---------------------------------------------
  // Calculate duty
  // ---------------------------------------------

  float duty = 0.0;

  if (period > 0 && high <= period)
  {
    duty =
      ((float)high / (float)period) * 100.0;
  }

  // ---------------------------------------------
  // OLED
  // ---------------------------------------------

  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Title

  display.setCursor(0, 0);
  display.println("PWM METER From MOIZ");

  display.println("--------------------");

  if (!signalOK || period == 0)
  {
    display.setCursor(0, 22);
    display.println("No PWM signal");

    display.setCursor(0, 38);
    display.println("INPUT: GPIO18");

    display.display();

    Serial.println("No PWM signal");

    return;
  }

  // ---------------------------------------------
  // Frequency
  // ---------------------------------------------

  display.setCursor(0, 16);
  display.print("Frequency:");

  printFrequencyOLED(frequency);

  // ---------------------------------------------
  // Duty
  // ---------------------------------------------

  display.setCursor(0, 30);
  display.print("Duty:     ");

  display.print(duty, 1);
  display.print(" %");

  // ---------------------------------------------
  // Period
  // ---------------------------------------------

  display.setCursor(0, 42);
  display.print("Period:   ");

  if (period >= 1000)
  {
    display.print(period / 1000.0, 2);
    display.print(" ms");
  }
  else
  {
    display.print(period);
    display.print(" us");
  }

  // ---------------------------------------------
  // HIGH
  // ---------------------------------------------

  display.setCursor(0, 54);
  display.print("HIGH:     ");

  if (high >= 1000)
  {
    display.print(high / 1000.0, 2);
    display.print(" ms");
  }
  else
  {
    display.print(high);
    display.print(" us");
  }

  display.display();

  // ---------------------------------------------
  // Serial monitor
  // ---------------------------------------------

  Serial.println("------------------------------");

  Serial.print("Frequency: ");

  if (frequency >= 1000000)
  {
    Serial.print(
      frequency / 1000000.0,
      3
    );

    Serial.println(" MHz");
  }
  else if (frequency >= 1000)
  {
    Serial.print(
      frequency / 1000.0,
      3
    );

    Serial.println(" kHz");
  }
  else
  {
    Serial.print(
      frequency,
      2
    );

    Serial.println(" Hz");
  }

  Serial.print("Duty:     ");
  Serial.print(duty, 2);
  Serial.println(" %");

  Serial.print("Period:   ");
  Serial.print(period);
  Serial.println(" us");

  Serial.print("HIGH:     ");
  Serial.print(high);
  Serial.println(" us");
}