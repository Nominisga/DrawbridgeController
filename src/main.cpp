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

      // Ignore repeat frames
      if (!(IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT)) {

        command = IrReceiver.decodedIRData.command;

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

  switch (command) {
    case openCommand: // Open command
      Serial.println("Opening bridge");
      digitalWrite(AIN1, HIGH);
      digitalWrite(AIN2, LOW);
      digitalWrite(BIN1, HIGH);
      digitalWrite(BIN2, LOW);
      analogWrite(PWMA, 255); // Full speed
      analogWrite(PWMB, 255); // Full speed

      motorRunTime = 2000; // Set the motor run time to 5 seconds for opening

      motorStartTime = millis(); // Record the time when the motor started

      motorRunning = true; // Set the motor running flag
      break;

    case closeCommand: // Close command
      Serial.println("Closing bridge");
      digitalWrite(AIN1, LOW);
      digitalWrite(AIN2, HIGH);
      digitalWrite(BIN1, LOW);
      digitalWrite(BIN2, HIGH);
      analogWrite(PWMA, 255); // Full speed
      analogWrite(PWMB, 255); // Full speed

      motorRunTime = 1800; // Set the motor run time to 5 seconds for closing

      motorStartTime = millis(); // Record the time when the motor started

      motorRunning = true; // Set the motor running flag
      break;

    default:
      Serial.println("Unknown command");
      break;
  }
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

