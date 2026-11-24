#include <Arduino.h>
#include <IRremote.hpp>

const int receiverPin = 2;

// put function declarations here:
int irRecieve();

void setup() {
  IrReceiver.begin(receiverPin);

  Serial.begin(9600);
}

void loop() {
  irRecieve();
}

// put function definitions here:
int irRecieve() {
  if (IrReceiver.decode()) {

      if (IrReceiver.decodedIRData.protocol == NEC) {
          int command = IrReceiver.decodedIRData.command;

          Serial.print("Received command: ");
          Serial.println(command);

          IrReceiver.resume();
          return command;
      }

      IrReceiver.resume();
  }

  return -1;
}
