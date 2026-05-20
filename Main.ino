#include <LiquidCrystal_I2C.h>
#include <Wire.h>

const int buttonPins[] = { 4 };

const int happyFSR = A0;
const int sadFSR = A1;
const int winFSR = A2;

const int buzzer = 10;

const int happyLed = 2;
const int sadLed = 3;

const int In1 = 9;
const int In2 = 8;

long randNumber;

#define FORCE_SENSOR_PIN A0

int fsrReading = analogRead(sensor1);  // Read sensor value


void setup() {
  pinMode(5, INPUT_PULLUP);
  pinMode(3, OUTPUT);
  pinMode(4, INPUT_PULLUP);
  pinMode(happyFSR, INPUT);
  pinMode(sadFSR, INPUT);
  pinMode(winFSR, INPUT);
  pinMode(buzzer, OUTPUT);
  
  pinMode(In1, OUTPUT);
  pinMode(In2, OUTPUT);
  
  pinMode(happyLed, OUTPUT);
  pinMode(sadLed, OUTPUT);
  
  Serial.begin(9600);

  randomSeed(analogRead(A2));

  lcd1.begin();
  lcd1.backlight();
}

void loop() {
  int input1 = analogRead(happyFSR);
  int input2 = analogRead(sadFSR);
  int input3 = analogRead(winFSR);

  if (digitalRead(4) == HIGH) {
    randNumber = random(2000, 4000);
    Serial.println(randNumber);
    digitalWrite(In1, HIGH);
    digitalWrite(In2, LOW);
    delay(randNumber);
  } else {
    digitalWrite(In1, LOW);
    digitalWrite(In2, LOW);
  }
  if (digitalRead(5) == HIGH) {
    randNumber = random(1, 6);
    delay(1500);
    lcd1.setCursor(0, 0);
    lcd1.print("You rolled:");
    lcd1.setCursor(0, 1);
    lcd1.print(randNumber);
  } else {
    lcd1.clear();
  }

  // Print the reading to the Serial Monitor for calibration
  Serial.print("FSR Reading = ");
  Serial.println(fsrReading);

  // Map the analog reading (0-1023) to LED brightness (0-255)
  int brightness = map(fsrReading, 0, 1023, 0, 255);
  analogWrite(Led1, brightness);

  delay(100);
  
  if (input1 > 100){
    digitalWrite(happyLed, HIGH);
    happySound();
    delay(2000);
    digitalWrite(happyLed, LOW);
    delay(1000);
  }
  Serial.println(input1);

  if (input2 > 100){
    digitalWrite(sadLed, HIGH);
    sadSound();
    delay(2000);
    digitalWrite(sadLed, LOW);
    delay(1000);
  }
  Serial.println(input2);

  if (input3 > 100){
    winSound();
  }
  Serial.println(input3);

}

void happySound() {
  tone(buzzer, 523);
  delay(150);

  tone(buzzer, 659);
  delay(150);

  tone(buzzer, 784);
  delay(150);

  tone(buzzer, 1047);
  delay(300);

  noTone(buzzer);
  delay(100);
}

void sadSound() {
  tone(buzzer, 392);
  delay(300);

  tone(buzzer, 349);
  delay(300);

  tone(buzzer, 294);
  delay(500);


  noTone(buzzer);
  delay(100);
}


void winSound() {
  tone(buzzer, 523);
  delay(150);

  tone(buzzer, 659);
  delay(150);

  tone(buzzer, 784);
  delay(150);

  tone(buzzer, 1047);
  delay(300);

  tone(buzzer, 784);
  delay(150);

  tone(buzzer, 1047);
  delay(500);

  noTone(buzzer);
}
