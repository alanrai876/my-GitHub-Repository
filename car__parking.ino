#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int trigPin = 9;
const int echoPin = 10;
const int buzzerPin = 7;  // Buzzer on D7
const int led1Pin = 6;    // LED1 on D6
const int led2Pin = 5;    // LED2 on D5

const float MIN_DISTANCE = 2.0;
const float MAX_DISTANCE = 400.0;
const float ALERT_DISTANCE = 10.0;  // Distance threshold for alert (less than 10 cm)

// Timing variables for buzzer pattern and LED blink
unsigned long previousMillis = 0;
unsigned long buzzerInterval = 200;  // Start with 200ms for first beep
unsigned long ledInterval = 1000;    // 1000ms on, 1000ms off for 0.5 Hz blink
bool buzzerState = false;
bool ledState = false;
int buzzerStep = 0;  // 0: beep1, 1: pause1, 2: beep2, 3: pause2, 4: beep3, 5: pause3

void setup() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(led1Pin, OUTPUT);
  pinMode(led2Pin, OUTPUT);
  
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Distance Meter");
  delay(2000);
}

void loop() {
  unsigned long currentMillis = millis();
  
  // Take multiple readings and average
  const int numReadings = 5;
  float totalDistance = 0;
  int validReadings = 0;
  
  for (int i = 0; i < numReadings; i++) {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);
    
    long duration = pulseIn(echoPin, HIGH, 50000);
    float distance = duration * 0.0343 / 2;
    
    if (distance >= MIN_DISTANCE && distance <= MAX_DISTANCE) {
      totalDistance += distance;
      validReadings++;
    }
    delay(10);
  }
  
  float averageDistance = (validReadings > 0) ? totalDistance / validReadings : 0;
  if (averageDistance > MAX_DISTANCE) averageDistance = MAX_DISTANCE;
  
  // Debug output
  Serial.print("Average Distance: ");
  Serial.println((int)averageDistance);
  
  // LCD display
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Distance: ");
  if (validReadings > 0) {
    lcd.print((int)averageDistance);
    lcd.print(" cm");
  } else {
    lcd.print("Out of range");
  }
  
  // Alert logic: If distance < 10 cm, activate buzzer pattern and LED blink
  if (averageDistance > 0 && averageDistance < ALERT_DISTANCE) {
    // Buzzer pattern: beep (200ms) - pause (200ms) - beep (200ms) - pause (200ms) - beep (600ms) - pause (600ms) - repeat
    if (currentMillis - previousMillis >= buzzerInterval) {
      previousMillis = currentMillis;
      buzzerState = !buzzerState;
      if (buzzerState) {
        tone(buzzerPin, 1000);  // Beep at 1000 Hz
      } else {
        noTone(buzzerPin);
      }
      
      // Update buzzer step and interval
      buzzerStep++;
      if (buzzerStep > 5) buzzerStep = 0;  // Reset to start pattern
      switch (buzzerStep) {
        case 0: buzzerInterval = 200; break;  // Beep 1
        case 1: buzzerInterval = 200; break;  // Pause 1
        case 2: buzzerInterval = 200; break;  // Beep 2
        case 3: buzzerInterval = 200; break;  // Pause 2
        case 4: buzzerInterval = 600; break;  // Beep 3 (longer)
        case 5: buzzerInterval = 600; break;  // Pause 3 (longer)
      }
    }
    
    // LED blink: 0.5 per second (on 1s, off 1s)
    static unsigned long ledPreviousMillis = 0;
    if (currentMillis - ledPreviousMillis >= ledInterval) {
      ledPreviousMillis = currentMillis;
      ledState = !ledState;
      digitalWrite(led1Pin, ledState ? HIGH : LOW);
      digitalWrite(led2Pin, ledState ? HIGH : LOW);
    }
  } else {
    // Stop buzzer and turn off LEDs when distance >= 10 cm
    noTone(buzzerPin);
    digitalWrite(led1Pin, LOW);
    digitalWrite(led2Pin, LOW);
    buzzerStep = 0;  // Reset buzzer pattern
    buzzerState = false;
    ledState = false;
  }
  
  delay(10);  // Short delay to avoid overwhelming the loop
}