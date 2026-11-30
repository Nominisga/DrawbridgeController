#include <Arduino.h>
#include <IRremote.hpp>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int receiverPin = 2;

const int STBY = 4; // STBY pin for the motor driver
const int PWMA = 5; // PWMA pin for the motor driver
const int AIN1 = 6; // AIN1 pin for the motor driver
const int AIN2 = 7; // AIN2 pin for the motor driver
const int PWMB = 10; // PWMB pin for the motor driver
const int BIN1 = 9; // BIN1 pin for the motor driver
const int BIN2 = 12; // BIN2 pin for the motor driver

const int ledRed = 3;
const int ledGreen = 8;
const int ledBlue = 11;

const int buzzerPin = 13; // Buzzer pin

const int motorSpeed = 220; // Speed of the motor (0-255)

const int openCommand = 1; // Command to open the bridge
const int closeCommand = 2; // Command to close the bridge

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

bool oledReady = false; // Flag to indicate if the OLED display is ready

bool motorRunning = false;
unsigned long motorStartTime = 0; // Variable to track when the motor started running

unsigned long motorRunTime = 0;

int currentDirection = 0; // 1 for open, 2 for close

// put function declarations here:
int irRecieve();

void updateBridgeMotor(int command);

bool checkMotorTimer();

void oledDisplayStatus();

void updateLED();

void updateBuzzer();

void setup() {
  IrReceiver.begin(receiverPin);

  pinMode(STBY, OUTPUT);
  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);

  pinMode(ledRed, OUTPUT);
  pinMode(ledGreen, OUTPUT);
  pinMode(ledBlue, OUTPUT);

  pinMode(buzzerPin, OUTPUT);
  noTone(buzzerPin);

  digitalWrite(STBY, HIGH);

  Serial.begin(9600);
  Wire.begin();

  // Initialize the OLED display
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  if (!oledReady) {
    Serial.println(F("SSD1306 initialization failed"));
  } else {
    display.setRotation(1);
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("Drawbridge Controller"));
    display.display();
  }
}

void loop() {
  bool motorStopped = checkMotorTimer();

  int command = irRecieve();

  if (command != -1) {
    updateBridgeMotor(command);
  }

  updateLED();

  updateBuzzer();

  if (oledReady && (command != -1 ||  motorStopped)) {
    oledDisplayStatus();
  }
}

// put function definitions here:
int irRecieve() {
  if (!IrReceiver.decode()) {
    return -1;
  }

  int command = IrReceiver.decodedIRData.command;
  auto protocol = IrReceiver.decodedIRData.protocol;
  auto flags = IrReceiver.decodedIRData.flags;

  IrReceiver.resume();

  if (protocol != NEC ||
      (flags & IRDATA_FLAGS_IS_REPEAT) ||
      (command != openCommand && command != closeCommand)) {
    return -1;
  }

  return command;
}

void updateBridgeMotor(int command) {
  // Ignore commands that aren't OPEN or CLOSE
  if (command != openCommand && command != closeCommand) {
    Serial.println(F("Unknown command"));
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
      Serial.println(F("Reversing bridge direction to open"));
    } else {
      digitalWrite(AIN1, LOW);
      digitalWrite(AIN2, HIGH);
      digitalWrite(BIN1, LOW);
      digitalWrite(BIN2, HIGH);
      Serial.println(F("Reversing bridge direction to close"));
    }

    currentDirection = command;
    motorStartTime = millis();
    motorRunTime = min(elapsedTime, 1750); // Limit the run time to 1750 ms
    return;
  }

  // If already moving in the requested direction, leave it alone.
  if (motorRunning) {
    return;
  }

  // If stopped, begin a full movement in the requested direction.
  if (command == openCommand) {
    Serial.println(F("Opening bridge"));
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
    digitalWrite(BIN1, HIGH);
    digitalWrite(BIN2, LOW);
    motorRunTime = 1750;
  } else {
    Serial.println(F("Closing bridge"));
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, HIGH);
    motorRunTime = 1750;
  }

  analogWrite(PWMA, motorSpeed);
  analogWrite(PWMB, motorSpeed);

  currentDirection = command;
  motorStartTime = millis();
  motorRunning = true;
}

bool checkMotorTimer() {

  if (motorRunning) {

    unsigned long elapsedTime = millis() - motorStartTime;

    if (elapsedTime >= motorRunTime) {
      // Stop the motors after the specified run time
      analogWrite(PWMA, 0);
      analogWrite(PWMB, 0);
      motorRunning = false;
      Serial.println(F("Motors stopped"));
      return true; // Indicate that the motor has stopped
    }
  }
  return false;
}

void oledDisplayStatus() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Display the bridge mode
  //display.print("Mode: ");
  //if (bridgeMode == MANUAL) {
  //  display.println("MANUAL");
  //} else {
  //  display.println("AUTOMATIC");
  //}

  // Display the bridge state
  display.print(F("Bridge: "));
  if (motorRunning && currentDirection == openCommand) {
     display.println(F("OPENING"));
  } else if (motorRunning && currentDirection == closeCommand) {
      display.println(F("CLOSING"));
  } else if (!motorRunning && currentDirection == openCommand) {
      display.println(F("OPEN"));
  } else if (!motorRunning && currentDirection == closeCommand) {
      display.println(F("CLOSED"));
  } else {
      display.println(F("STOPPED"));
  }
  // Update the OLED display
  display.display();
}

void updateLED() {

  digitalWrite(ledRed, LOW);
  digitalWrite(ledGreen, LOW);
  digitalWrite(ledBlue, LOW);
  
  if (motorRunning && currentDirection == openCommand) {
    // Bridge is opening (flashingred)
    static unsigned long lastBlinkTime = 0;
    static bool ledState = false;

    if (millis() - lastBlinkTime >= 500) { // Toggle every 500 ms
      ledState = !ledState;
      lastBlinkTime = millis();
    }

    digitalWrite(ledRed, ledState ? HIGH : LOW);

  } else if (motorRunning && currentDirection == closeCommand) {
    // Bridge is closing (yellow)
    digitalWrite(ledRed, HIGH);
    digitalWrite(ledGreen, HIGH);

  } else if (!motorRunning && currentDirection == openCommand) {
    // Bridge is open (red)
    digitalWrite(ledRed, HIGH);
    digitalWrite(ledGreen, LOW);
    digitalWrite(ledBlue, LOW);
  } else if (!motorRunning && currentDirection == closeCommand) {
    // Bridge is closed (green)
    digitalWrite(ledRed, LOW);
    digitalWrite(ledGreen, HIGH);
    digitalWrite(ledBlue, LOW);
  } else {
    // Bridge is stopped or in an unknown state (blue)
    digitalWrite(ledRed, LOW);
    digitalWrite(ledGreen, LOW);
    digitalWrite(ledBlue, HIGH); // Blue for stopped/unknown state
  }
}

void updateBuzzer() {
  static unsigned long lastBuzzerToggleTime = 0;
  static bool buzzerOn = false;

  const unsigned long buzzerInterval = 500; // Buzzer toggle interval in milliseconds
  // tone(buzzerPin, 2000); // Start the buzzer at 1kHz frequency
  if (motorRunning) {
    if (millis() - lastBuzzerToggleTime >= buzzerInterval) {
      buzzerOn = !buzzerOn;
      lastBuzzerToggleTime = millis();

      if (buzzerOn) {
        tone(buzzerPin, 2000); // Turn on the buzzer
      } else {
        noTone(buzzerPin); // Turn off the buzzer
      }
    }
  } else {
    noTone(buzzerPin);
    buzzerOn = false;
    lastBuzzerToggleTime = millis(); // Reset the timer when the motor stops
  }
}
