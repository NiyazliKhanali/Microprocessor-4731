#include <avr/io.h>
#include <avr/interrupt.h>

volatile uint8_t countdown = 0; // volatile: modified in both ISRs

void setup() {
  Serial.begin(9600);
  cli(); // disable interrupts during configuration

  // --- LED setup (Pin B5) ---
  DDRB |= (1 << DDB5);          // B5 = output
  PORTB &= ~(1 << PORTB5);      // LED off initially

  // --- Button setup (Pin D2 = INT0) ---
  DDRD &= ~(1 << DDD2);         // D2 = input
  PORTD |= (1 << PORTD2);       // enable pull-up resistor

  // --- External Interrupt (INT0) ---
  EICRA &= ~(1 << ISC00);       // \
  EICRA |= (1 << ISC01);        //  trigger on FALLING edge only

  EIMSK |= (1 << INT0);         // enable INT0 interrupt

  // --- Timer1 CTC mode ---
  TCCR1A = 0;                   // plain mode, no PWM
  TCCR1B = 0;                   // clear timer config
  TCCR1B |= (1 << WGM12);      // CTC mode: reset on match
  OCR1A = 249;                  // compare value → 1ms interval
  TCCR1B |= (1 << CS11) | (1 << CS10); // prescaler = 64
  TIMSK1 |= (1 << OCIE1A);     // enable compare match interrupt

  sei(); // re-enable interrupts
}

void loop() {
  // everything handled by ISRs
}

// fires when button is pressed (falling edge on D2)
ISR(INT0_vect) {
  Serial.println("HIGH");
  PORTB |= (1 << PORTB5); // turn LED on
  countdown = 10;          // start 10ms countdown
}

// fires every 1ms via Timer1 compare match
ISR(TIMER1_COMPA_vect) {
  if (countdown > 0) {
    countdown--;            // tick down each ms
    if (countdown == 0) {   // reached zero
      Serial.println("LOW");
      PORTB &= ~(1 << PORTB5); // turn LED off
    }
  }
}