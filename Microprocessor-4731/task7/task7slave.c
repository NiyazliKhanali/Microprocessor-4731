#include <Arduino.h>
void setup() {
  Serial.begin(9600);

  // Set MISO (PB4) as OUTPUT
  DDRB |= (1 << PB4);

  // Enable SPI in Slave mode
  SPCR = (1 << SPE);
}

void loop() {
  // Wait until data is received
  if (SPSR & (1 << SPIF)) {
    uint8_t received = SPDR;   // Read data
    Serial.println(received);
  }
}