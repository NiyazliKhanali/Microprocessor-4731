#include <avr/io.h>
#include <util/delay.h>

uint8_t a, b;        // input numbers
uint8_t result;      // subtraction output
uint8_t sreg;        // captured status register
int newData = 0;     // flag: 1 when input is ready

void setup() {
  Serial.begin(9600);
  delay(2000);       // wait for serial monitor to open
  Serial.println("Enter two numbers separated by a space or comma (e.g., 10 20): ");
}

void loop() {
  if (Serial.available() > 0) {
    a = Serial.parseInt(); // read first number
    b = Serial.parseInt(); // read second number

    if (Serial.read() == '\n') { // wait for complete input
      newData = 1;
    }
  }

  if (newData == 1) {
    asm volatile (
      "mov r16, %2    \n" // r16 = a
      "mov r17, %3    \n" // r17 = b
      "sub r16, r17   \n" // r16 -= r17, updates SREG
      "in r18, __SREG__\n"// capture SREG immediately after sub
      "mov %0, r16    \n" // save result
      "mov %1, r18    \n" // save SREG
      : "=r"(result), "=r"(sreg)  // outputs: result, sreg
      : "r"(a), "r"(b)            // inputs: a, b
      : "r16", "r17", "r18"       // clobbered registers
    );

    Serial.print("Result (R16): ");
    Serial.println(result);

    Serial.print("SREG: ");
    Serial.println(sreg, BIN);    // print as binary

    Serial.print("Zero Flag (Z): ");
    Serial.println((sreg & (1 << 1)) ? "SET" : "CLEAR"); // bit1: a == b
    
    Serial.print("Carry Flag (C): ");
    Serial.println((sreg & (1 << 0)) ? "SET" : "CLEAR"); // bit0: a < b

    newData = 0; // reset flag
    Serial.println("Enter two numbers separated by a space or comma (e.g., 10 20): ");
  }
}