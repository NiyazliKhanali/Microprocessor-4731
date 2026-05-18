#include <Arduino.h>
volatile uint8_t can_send = 1;
volatile uint8_t data_index = 0;
volatile uint8_t send_flag = 0;
uint8_t values[3] = {85, 170, 255};

void setup() {
  Serial.begin(9600);

  // Set MOSI (PB3), SCK (PB5), SS (PB2) as OUTPUT
  DDRB |= (1 << PB3) | (1 << PB5) | (1 << PB2);

  // Enable SPI, set as Master, set clock (fosc/16)
  SPCR = (1 << SPE) | (1 << MSTR) | (1 << SPR0) | (1 << SPIE);

  TCCR1A = 0;
  TCCR1B = (1 << CS12) | (1 << CS10); // 1024
  TCNT1 = 49991;

  TIMSK1 = (1 << TOIE1);

  sei();
}

ISR(TIMER1_OVF_vect) {
  TCNT1 = 49991;

  if(can_send) send_flag = 1;
}

ISR(SPI_STC_vect) {
  PORTB |= (1 << PB2);
  can_send = 1;
}

void spi_send(uint8_t data) {
  PORTB &= ~(1 << PB2);   // SS LOW → select slave

  can_send = 0;
  SPDR = data;
}

void loop() {
  if (send_flag && can_send) {
    send_flag = 0;

    spi_send(values[data_index]);
    data_index = (data_index + 1) % 3;
  }
}