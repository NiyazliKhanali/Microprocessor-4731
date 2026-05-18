#include <util/delay.h>
#include <avr/io.h>

#define F_CPU 16000000UL
#define SLA 8

void TWI_init() {
    PRR &= ~(1 << PRTWI); // enable TWI

    TWSR = 0x00; // prescaler = 1
    TWBR = 72;   // ~100kHz
    // TWBR = 12;   // ~400kHz

    TWCR = (1 << TWEN); // enable TWI
}

void TWI_start() {
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));
}

void TWI_stop() {
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
}

void TWI_write(uint8_t data) {
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));
}

uint8_t TWI_read_last_byte() {
    TWCR = (1 << TWINT) | (1 << TWEN); // NACK
    while (!(TWCR & (1 << TWINT)));
    return TWDR;
}

void setup() {
    Serial.begin(9600);
    DDRD &= ~(1 << PD2);
    PORTD |= (1 << PD2);

    DDRB |= (1 << PB0);

    TWI_init();
}

void loop() {
    uint8_t state = !(PIND & (1 << PD2));

    // WRITE
    TWI_start();
    if ((TWSR & 0xF8) != 0x08) return; // START condition transmitted successfully

    TWI_write((SLA << 1) | 0);
    if ((TWSR & 0xF8) != 0x18) return; // SLA+W transmitted, ACK received

    TWI_write(state);
    if ((TWSR & 0xF8) != 0x28) return; // Data byte transmitted, ACK received

    // REPEATED START
    TWI_start();
    if ((TWSR & 0xF8) != 0x10) return; // Repeated START transmitted

    TWI_write((SLA << 1) | 1);
    if ((TWSR & 0xF8) != 0x40) return; // SLA+R transmitted, ACK received

    uint8_t received = TWI_read_last_byte();

    TWI_stop();

    if (received)
        PORTB |= (1 << PB0);
    else
        PORTB &= ~(1 << PB0);

    _delay_ms(50);
}