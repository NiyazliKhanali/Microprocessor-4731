#include <avr/io.h>
#include <avr/interrupt.h>

volatile uint32_t ms_counter = 0;  // global millisecond clock
volatile uint8_t button_event = 0; // flag: button was pressed
volatile uint8_t last_button = 1;  // previous button state (1 = not pressed)
volatile uint8_t action_index = 0; // current position in action sequence
volatile uint8_t mode = 0;         // current active mode (1=A, 2=B, 3=C)

// forward declarations for assembly jumps
extern "C" { void modeA_entry() __attribute__((used)); }
extern "C" { void modeB_entry() __attribute__((used)); }
extern "C" { void modeC_entry() __attribute__((used)); }

extern "C" {
  void action0();  // no-op, advance sequence
  void action1();  // toggle LED
  void action2();  // LED on
  void action3();  // reset sequence
}

// Timer1 CTC: 1ms ticks (same as previous code)
void timer1_init() {
  TCCR1A = 0;
  TCCR1B = (1 << WGM12);
  OCR1A = 249;                          // 1ms interval
  TCCR1B |= (1 << CS11) | (1 << CS10); // prescaler 64
  TIMSK1 |= (1 << OCIE1A);
}

// fires every 1ms
ISR(TIMER1_COMPA_vect) {
  ms_counter++;

  uint8_t current = PINB & (1 << PINB0); // read button pin

  if (last_button && !current) {  // falling edge = button pressed
    button_event = 1;
  }

  last_button = current; // store for next comparison
}

// function pointer type for mode loops
typedef void (*mode_loop_t)();

// mode jump table: index maps to mode function
mode_loop_t mode_loops[] = {
  modeC_entry,  // 0: default
  modeA_entry,  // 1
  modeB_entry,  // 2
  modeC_entry   // 3
};

// jumps to current mode's function via assembly
void go_back_to_mode() {
  mode_loop_t target = mode_loops[mode];

  asm volatile(
    "mov r30, %A0    \n\t" // load low byte of address into Z-low
    "mov r31, %B0    \n\t" // load high byte of address into Z-high
    "ijmp            \n\t" // indirect jump to address in Z register
    :
    : "r" (target)
    : "r30", "r31"
  );
}

// busy-waits in assembly until button pin goes LOW
void wait_for_press() {
  asm volatile(
    "wait:\n\t"
    "sbic %[pinreg], %[bit]\n\t" // skip next if pin is LOW (pressed)
    "rjmp wait\n\t"              // else loop back
    :
    : [pinreg] "I" (_SFR_IO_ADDR(PINB)),
      [bit] "I" (PINB0)
  );
}

// Mode A: slow blink (500ms toggle)
void modeA_entry() {
  Serial.println("A");
  mode = 1;
  uint32_t last_toggle = 0;

  while (1) {
    if (button_event) {
      button_event = 0;
      run_action();             // handle button press
    }

    if (ms_counter - last_toggle >= 500) {
      PORTB ^= (1 << PORTB5);  // toggle every 500ms
      last_toggle = ms_counter;
    }
  }
}

// Mode B: double-flash pattern (ON-OFF-ON-LONG OFF)
void modeB_entry() {
  Serial.println("B");
  mode = 2;
  uint32_t last_toggle = ms_counter;
  uint8_t state = 0;

  while (1) {
    if (button_event) {
      button_event = 0;
      run_action();
    }

    uint32_t now = ms_counter;

    if (state == 0 && now - last_toggle >= 100) {
      PORTB |= (1 << PORTB5);      // ON
      last_toggle = now; state = 1;
    }
    else if (state == 1 && now - last_toggle >= 100) {
      PORTB &= ~(1 << PORTB5);     // OFF
      last_toggle = now; state = 2;
    }
    else if (state == 2 && now - last_toggle >= 100) {
      PORTB |= (1 << PORTB5);      // ON again
      last_toggle = now; state = 3;
    }
    else if (state == 3 && now - last_toggle >= 700) {
      PORTB &= ~(1 << PORTB5);     // long OFF
      last_toggle = now; state = 0;
    }
  }
}

// Mode C: fast blink (100ms toggle)
void modeC_entry() {
  Serial.println("C");
  mode = 3;
  uint32_t last_toggle = 0;

  while (1) {
    if (button_event) {
      button_event = 0;
      run_action();
    }

    if (ms_counter - last_toggle >= 100) {
      PORTB ^= (1 << PORTB5);  // toggle every 100ms
      last_toggle = ms_counter;
    }
  }
}

void setup() {
  Serial.begin(9600);

  DDRB |= (1 << DDB5);       // B5 = output (LED)
  DDRB &= ~(1 << DDB0);      // B0 = input (button)
  PORTB |= (1 << PORTB0);    // enable pull-up on button

  timer1_init();
  sei();

  wait_for_press();           // block until first button press

  // confirmation flash
  PORTB |= (1 << PORTB5);
  _delay_ms(200);
  PORTB &= ~(1 << PORTB5);

  // count presses within 2 seconds to select mode
  uint8_t count = 0;
  button_event = 0;
  uint32_t start_time = ms_counter;

  while (ms_counter - start_time < 2000) {
    if (button_event) {
      button_event = 0;
      count++;                // count each press
    }
  }

  // jump directly to selected mode via assembly
  if (count == 1)       { asm volatile("jmp modeA_entry"); }
  else if (count == 2)  { asm volatile("jmp modeB_entry"); }
  else                  { asm volatile("jmp modeC_entry"); }
}

// action sequence: cycles through 0→1→2→3→0
void action0() {
  Serial.println(0);
  action_index++;
  go_back_to_mode();   // return to active mode
}

void action1() {
  Serial.println(1);
  PORTB ^= (1 << PORTB5); // toggle LED
  action_index++;
  go_back_to_mode();
}

void action2() {
  Serial.println(2);
  PORTB |= (1 << PORTB5); // LED on
  action_index++;
  go_back_to_mode();
}

void action3() {
  Serial.println(3);
  action_index = 0;        // reset sequence back to action0
  go_back_to_mode();
}

// function pointer type for actions
typedef void (*handler_t)();

// action jump table: index maps to action function
handler_t jump_table[] = {
  action0,
  action1,
  action2,
  action3
};

// jumps to current action via assembly (same pattern as go_back_to_mode)
void run_action() {
  handler_t target = jump_table[action_index];

  asm volatile(
    "mov r30, %A0    \n\t" // Z-low = low byte of address
    "mov r31, %B0    \n\t" // Z-high = high byte of address
    "ijmp            \n\t" // jump to action function
    :
    : "r" (target)
    : "r30", "r31"
  );
}

void loop() {} // everything runs via ISR and mode loops