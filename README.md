#include <QTRSensors.h>
#include <NewPing.h>
#include <SPI.h>
#include <MFRC522.h>

//Right motor
const int ENA = 5;
const int IN1 = 7;
const int IN2 = 8;
//Left motor
const int ENB = 6;
const int IN3 = 4;
const int IN4 = 3;
//Trig Echo joined(Echo IIC SDA)
const int SONAR_PIN = A4;
const int S2 = 9;
const int S3 = A5;
const int COLOUR_OUT = 2;
const int RFID_SS = 10;


//settings
// the numbers I tune on the real track 
const int BASE_SPEED = 140; // speed on straight line
const float KP = 0.08;  //how hard to steer back to the line
const int TURN_SPEED = 150; // speed when spiing at intersection
const int BLACK = 700; // caliberated reading above this balck (0-1000)
const int WHITE = 200; //caliberated reading bellow this = white
const int GREEN_LIMIT = 60; //set from colour test numbers
const int FIND_DISTANCE =  40; //cm the distance in which the kid was found in



QTRSensors qtr;
const uint8_t SENSOR_COUNT = 4;
uint16_t sensorValues[SENSOR_COUNT];

NewPing Sonar(SONAR_PIN, SONAR_PIN, 200);  //same pin twice = one-pin mode 
MFRC522 rfid(RFID_SS, UINT8_MAX); // UINT8 = no reset wire

char turnPlan[17] = "LRSL";
int turnCount = 4;
int turnIndex = 0; //which makes theinterection we are up to 


//the robot is always in one state (one job at a time)
enum State { WAITING, FOLLOW_LINE, RESCUE, FINISHED};
State state = WAITING;


uint16_t lastPosition = 1500;

void setMotor(int en, int inA, int inB, int speed) {
  if(speed>= 0) {
    digitalWrite(inA,HIGH);//forward
    digitalWrite(inB, LOW);
  }else{
    digitalWrite(inA,LOW); // backward
    digitalWrite(inB,HIGH);
    speed = -speed;
  }
  analogWrite(en, constrain(speed, 0, 255));
}

void drive(int left, int right) {
  setMotor(ENB, IN3, IN4, left);
  setMotor(ENA,IN1, IN2, right);
}

uint16_t readLine() {
  return qtr.readLineBlack(sensorValues); //0 = far left, 100 = centre, 3000 = far right
}


void followLine(uint16_t position) {
  int error = (int)position - 1500;
  int correction = error * KP;
  drive(BASE_SPEED + correction, BASE_SPEED - correction);
}

//returns true if all 4 sensors see white (we have lost the line)
boolean lostLine() {
  for (int i = 0; i < SENSOR_COUNT; i++) {
    if (sensorValues[i] > WHITE) {
      return false;
    }
  }
  return true;
}

void spinUntilLine(int direction, int waitTime) {
  if(direction == 1) {
    drive(-TURN_SPEED, TURN_SPEED);
  }else {
    drive(TURN_SPEED, -TURN_SPEED);
  }
  delay(waitTime);

  boolean found = false;
  unsigned long spinStart = millis();
  while(found == false) {
    readLine();
    if (sensorValues[1] > BLACK || sensorValues[2] > BLACK) {
      found = true;
    }
    if (millis() - spinStart > 4000) {
      found = true;
    }
  }
  drive(0, 0);
}

void handleIntersection() {
  drive(130, 130);
  delay(250);
  drive(0, 0);

  char turn = 'S';
  if (turnIndex < turnCount) {
    turn = turnPlan[turnIndex];
  }
  turnIndex = turnIndex +1;

  Serial.print("Intersection");
  Serial.print(turnIndex);
  Serial.print(": ");
  Serial.println(turn);

  if (turn == 'L') {
    spinUntilLine(1, 300);
  }
  if (turn == 'R') {
    spinUntilLine(2,300);
  }
}

void recoverLine() {
  if (lastPosition < 1500) {
    spinUntilLine(1, 0);
  }else {
    spinUntilLine(2, 0);
  }
}

void calibrateLineArray() {
  Serial.println("Calibrating...");
  delay(1000);
  for (int i = 0; i <200; i++) {
    if (i < 50) {
      drive(-100,100);
    } else if (i < 150) {
      drive(100, -100);
    }else {
      drive(-100, 100);
    }
    qtr.calibrate();
  }
  drive(0,0);
  Serial.println("Done calibrating");
}

int readRed() {
  digitalWrite(S2, LOW);
  digitalWrite(S3, LOW);
  delay(2);
  return pulseIn(COLOUR_OUT, LOW, 20000);
}

int readGreen() {
  digitalWrite(S2, HIGH);
  digitalWrite(S3, HIGH);
  delay(2);
  return pulseIn(COLOUR_OUT, LOW,20000);
}

int readBlue() {
  digitalWrite(S2, LOW);
  digitalWrite(S3, HIGH);
  delay(2);
  return pulseIn(COLOUR_OUT, LOW, 20000);
}

boolean inToxicWaste() {
  int red = readRed();
  int green = readGreen();
  int blue = readBlue();

  if(green == 0) {
    return false;
  }
  if (green < red && green < blue && green < GREEN_LIMIT) {
    return true;
  }
  return false;
}


//11 Rescue
void rescue() {
  Serial.println("Toxic waste! Looking for the student");
  drive(0, 0);
  delay(500);

  boolean foundStudent = false;
  unsigned long searchStart = millis();
  while (foundStudent == false && millis() - searchStart <8000) {
    int distance = Sonar.ping_cm();
    if (distance > 0 && distance < FIND_DISTANCE) {
      foundStudent = true;
    }else {
      drive(-110, 110);
      delay(40);
    }
  }
  drive(0, 0);
  delay(300);

  Serial.println("Pushing");
  unsigned long pushStart = millis();
  drive(170, 170);
  while (inToxicWaste() == true && millis() - pushStart <6000) { 
  }

  delay(500);
  drive(-150, -150);
  delay(700);
  drive(0, 0);
  Serial.println("student rescued");
}

boolean checkForTag() {
  if(!rfid.PICC_IsNewCardPresent()) return false;
  if(!rfid.PICC_ReadCardSerial()) return false;
  rfid.PICC_HaltA();
  return true;
}

unsigned long previousColour = 0;

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);
  pinMode(COLOUR_OUT, INPUT);

  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();
  qtr.setTypeRC();
  qtr.setSensorPins((const uint8_t[]){A0, A1, A2, A3}, SENSOR_COUNT);
  calibrateLineArray();
}

void loop() {
  if (state == WAITING && checkForTag()) {
    turnIndex = 0;
    delay(1000);
    state = FOLLOW_LINE;
  }
  if (state ==FOLLOW_LINE) {
    if (millis() - previousColour >= 60) {
      previousColour = millis();
      if (inToxicWaste()) {
        rescue();
        state = WAITING;
        return;
      }
    }

    int position = readLine();
    if (sensorValues[0] > BLACK && sensorValues[3] > BLACK) {
      handleIntersection();
    }else if (lostLine()) {
      recoverLine();
    }else {
      lastPosition = position;
      followLine(position);
    }
  }
}
