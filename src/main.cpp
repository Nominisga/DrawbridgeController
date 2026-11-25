#include <Arduino.h>
#include <IRremote.hpp>

const int receiverPin = 2;

const int STBY = 4; // STBY pin for the motor driver
const int PWMA = 5; // PWMA pin for the motor driver
const int AIN1 = 6; // AIN1 pin for the motor driver
const int AIN2 = 7; // AIN2 pin for the motor driver
const int PWMB = 8; // PWMB pin for the motor driver
const int BIN1 = 9; // BIN1 pin for the motor driver
const int BIN2 = 10; // BIN2 pin for the motor driver

const int openCommand = 1; // Command to open the bridge
const int closeCommand = 2; // Command to close the bridge

bool motorRunning = false;
unsigned long motorStartTime = 0; // Variable to track when the motor started running

unsigned long motorRunTime = 0;

int currentDirection = 0; // 1 for open, 2 for close

// put function declarations here:
int irRecieve();

void updateBridgeMotor(int command);

void checkMotorTimer();

void setup() {
  IrReceiver.begin(receiverPin);

  pinMode(STBY, OUTPUT);
  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);

  digitalWrite(STBY, HIGH);

  Serial.begin(9600);
}

void loop() {
  int command = irRecieve();

  if (command != -1) {
    updateBridgeMotor(command);
  }

  checkMotorTimer();
}

// put function definitions here:
int irRecieve() {
  if (IrReceiver.decode()) {

    int command = -1;

    if (IrReceiver.decodedIRData.protocol == NEC) {
      Serial.println(IrReceiver.decodedIRData.command);

      // Ignore repeat frames
      if (!(IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT)) {

        command = IrReceiver.decodedIRData.command;
        Serial.println(IrReceiver.decodedIRData.command);

        Serial.print("Received command: ");
        Serial.println(command);
      }
    }

    IrReceiver.resume();

    return command;
  }

  return -1;
}

void updateBridgeMotor(int command) {
  // Ignore commands that aren't OPEN or CLOSE
  if (command != openCommand && command != closeCommand) {
    Serial.println("Unknown command");
    return;
  }

  // If the motor is already moving in the opposite direction,
  // reverse it for the amount of time it has already moved.
  if (motorRunning && command != currentDirection) {
    unsigned long elapsedTime = millis() - motorStartTime;

    // Set the new direction
    if (command == openCommand) {
      digitalWrite(AIN1, HIGH);
      digitalWrite(AIN2, LOW);
      digitalWrite(BIN1, HIGH);
      digitalWrite(BIN2, LOW);
      Serial.println("Reversing bridge direction to open");
    } else {
      digitalWrite(AIN1, LOW);
      digitalWrite(AIN2, HIGH);
      digitalWrite(BIN1, LOW);
      digitalWrite(BIN2, HIGH);
      Serial.println("Reversing bridge direction to close");
    }

    currentDirection = command;
    motorStartTime = millis();
    motorRunTime = elapsedTime;
    return;
  }

  // If already moving in the requested direction, leave it alone.
  if (motorRunning) {
    return;
  }

  // If stopped, begin a full movement in the requested direction.
  if (command == openCommand) {
    Serial.println("Opening bridge");
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
    digitalWrite(BIN1, HIGH);
    digitalWrite(BIN2, LOW);
    motorRunTime = 2000;
  } else {
    Serial.println("Closing bridge");
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, HIGH);
    motorRunTime = 1800;
  }

  analogWrite(PWMA, 255);
  analogWrite(PWMB, 255);

  currentDirection = command;
  motorStartTime = millis();
  motorRunning = true;
}

void checkMotorTimer() {

  if (motorRunning) {

    unsigned long elapsedTime = millis() - motorStartTime;

    if (elapsedTime >= motorRunTime) {
      // Stop the motors after the specified run time
      analogWrite(PWMA, 0);
      analogWrite(PWMB, 0);
      motorRunning = false;
      Serial.println("Motors stopped");
    }
  }
}

