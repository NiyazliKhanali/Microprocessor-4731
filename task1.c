const int ledPin = 13; // LED on pin 13

void setup() {
  pinMode(ledPin, OUTPUT); // set pin as output
}

void loop() {
  digitalWrite(ledPin, HIGH); // LED on
  delay(500);                 // wait 0.5s
  digitalWrite(ledPin, LOW);  // LED off
  delay(500);                 // wait 0.5s
}

// #include <avr/io.h>
// #include <util/delay.h>

// void setup() {
//   DDRB |= (1 << DDB5); // pin B5 = output
// }

// void loop() {
//   PORTB |= (1 << PORTB5);  // B5 HIGH → LED on
//   _delay_ms(500);           // wait 0.5s
//   PORTB &= ~(1 << PORTB5); // B5 LOW → LED off
//   _delay_ms(500);           // wait 0.5s
// }