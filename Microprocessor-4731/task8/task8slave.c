#include <avr/io.h>
#include <avr/interrupt.h>

#define SLA 8

volatile uint8_t received = 0;

void TWI_slave_init(uint8_t address) {
    PRR &= ~(1 << PRTWI);

    TWAR = (address << 1);

    TWCR = (1 << TWEN) | (1 << TWEA) | (1 << TWIE); // enable + ACK + interrupt

    sei();
}

ISR(TWI_vect) {
  switch (TWSR & 0xF8) {

      // Master → Slave
      case 0x80:
          received = TWDR;
          TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA) | (1 << TWIE);
          break;

      // Master requests data
      case 0xA8:
      {
          uint8_t state = !(PIND & (1 << PD2)); // button
          TWDR = state;
          TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA) | (1 << TWIE);
          break;
      }

      default:
          TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA) | (1 << TWIE);
  }
}

void setup() {
  DDRD &= ~(1 << PD2);   // button input
  PORTD |= (1 << PD2);   // pull-up

  DDRB |= (1 << PB0);    // LED output

  TWI_slave_init(SLA);
}

void loop() {
  if (received)
      PORTB |= (1 << PB0);
  else
      PORTB &= ~(1 << PB0);
}