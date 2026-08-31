#include <EEPROM.h>
#include <LiquidCrystal.h>

LiquidCrystal lcd(2, 3, 4, 5, 6, 7);

long duration, inches;
int set_val, percentage;
bool state = false;
bool pump = false;

// ----------------------------
// Adjustable Thresholds
// ----------------------------
const int LOW_LEVEL = 30;      // Auto mode starts pump below this
const int AUTO_STOP = 95;      // Auto mode stops pump here
const int MANUAL_STOP = 99;    // Manual mode safety cutoff

void setup()
{
  lcd.begin(16, 2);
  lcd.print("WATER LEVEL:");
  lcd.setCursor(0, 1);
  lcd.print("PUMP:OFF MANUAL");

  pinMode(8, OUTPUT);          // HC-SR04 Trigger
  pinMode(9, INPUT);           // HC-SR04 Echo
  pinMode(10, INPUT_PULLUP);   // Set button
  pinMode(11, INPUT_PULLUP);   // Auto/Manual switch
  pinMode(12, OUTPUT);         // Relay

  set_val = EEPROM.read(0);

  if (set_val > 150)
    set_val = 150;
}

void loop()
{
  // ----------------------------
  // Ultrasonic Measurement
  // ----------------------------
  digitalWrite(8, LOW);
  delayMicroseconds(2);

  digitalWrite(8, HIGH);
  delayMicroseconds(10);

  digitalWrite(8, LOW);

  duration = pulseIn(9, HIGH);

  inches = microsecondsToInches(duration);

  percentage = (set_val - inches) * 100 / set_val;

  if (percentage < 0)
    percentage = 0;

  if (percentage > 100)
    percentage = 100;

  // ----------------------------
  // Display Water Level
  // ----------------------------
  lcd.setCursor(12, 0);
  lcd.print("    ");
  lcd.setCursor(12, 0);
  lcd.print(percentage);
  lcd.print("%");

  bool autoMode = digitalRead(11);

  // ----------------------------
  // Pump Logic
  // ----------------------------
  if (autoMode)
  {
    // AUTO MODE

    if (percentage < LOW_LEVEL)
      pump = true;

    if (percentage >= AUTO_STOP)
      pump = false;
  }
  else
  {
    // MANUAL MODE
    // Safety stop

    if (percentage >= MANUAL_STOP)
      pump = false;
  }

  digitalWrite(12, !pump);

  // ----------------------------
  // Pump Status
  // ----------------------------
  lcd.setCursor(5, 1);

  if (pump)
    lcd.print("ON ");
  else
    lcd.print("OFF");

  // ----------------------------
  // Display Mode
  // ----------------------------
  lcd.setCursor(9, 1);

  if (autoMode)
    lcd.print("AUTO   ");
  else
    lcd.print("MANUAL ");

  // ----------------------------
  // Button Functions
  // ----------------------------

  // Save tank height in Auto mode
  if (!digitalRead(10) && !state && autoMode)
  {
    state = true;
    set_val = inches;
    EEPROM.write(0, set_val);
  }

  // Toggle pump in Manual mode
  if (!digitalRead(10) && !state && !autoMode)
  {
    state = true;
    pump = !pump;
  }

  if (digitalRead(10))
    state = false;

  delay(500);
}

long microsecondsToInches(long microseconds)
{
  return microseconds / 74 / 2;
}