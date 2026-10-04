// Demo: print each new debounced keypress over UART at 9600 8N1.
//
// Wiring (default, ATmega328P DIP-28):
//   Rows:    PD4..PD7 (keypad pins 1..4)
//   Columns: PB0..PB3 (keypad pins 5..8)
//   UART TX: PD1 to a USB-serial adapter's RX line (ground shared).
//
// Builds also for ATmega32: UART TX is on PD1 there as well.

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#include "keypad.h"
#include "keypad_config.h"

#ifndef F_CPU
#define F_CPU 8000000UL
#endif

#define BAUD 9600UL
#define UBRR_VALUE ((F_CPU / (16UL * BAUD)) - 1UL)

// Tick period. 5 ms * KEYPAD_DEBOUNCE_TICKS (default 3) = 15 ms to register,
// which is comfortably below human tap duration and above typical switch
// bounce.
#define TICK_MS 5

static void uart_init(void)
{
#if defined(__AVR_ATmega328P__)
    UBRR0H = (uint8_t)(UBRR_VALUE >> 8);
    UBRR0L = (uint8_t)(UBRR_VALUE & 0xFF);
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); // 8N1.
#elif defined(__AVR_ATmega32__)
    UBRRH = (uint8_t)(UBRR_VALUE >> 8);
    UBRRL = (uint8_t)(UBRR_VALUE & 0xFF);
    UCSRB = (1 << TXEN);
    UCSRC = (1 << URSEL) | (1 << UCSZ1) | (1 << UCSZ0); // 8N1.
#else
#error "Unsupported MCU for demo UART. Add a branch for your part."
#endif
}

static void uart_write(char c)
{
#if defined(__AVR_ATmega328P__)
    while (!(UCSR0A & (1 << UDRE0))) { }
    UDR0 = (uint8_t)c;
#elif defined(__AVR_ATmega32__)
    while (!(UCSRA & (1 << UDRE))) { }
    UDR = (uint8_t)c;
#endif
}

static void uart_puts(const char *s)
{
    while (*s) {
        uart_write(*s++);
    }
}

static void timer0_init_5ms(void)
{
    // CTC, prescaler 1024, OCR = F_CPU * TICK_MS / 1000 / 1024 - 1.
    // At 8 MHz and TICK_MS=5 that's 39 (actual period ~5.0 ms).
    const uint32_t ocr = (F_CPU / 1000UL) * TICK_MS / 1024UL - 1UL;

#if defined(__AVR_ATmega328P__)
    TCCR0A = (1 << WGM01);                  // CTC.
    TCCR0B = (1 << CS02) | (1 << CS00);     // Prescaler 1024.
    OCR0A = (uint8_t)ocr;
    TIMSK0 = (1 << OCIE0A);
#elif defined(__AVR_ATmega32__)
    TCCR0 = (1 << WGM01) | (1 << CS02) | (1 << CS00); // CTC, prescaler 1024.
    OCR0 = (uint8_t)ocr;
    TIMSK = (1 << OCIE0);
#endif
}

#if defined(__AVR_ATmega328P__)
ISR(TIMER0_COMPA_vect)
{
    keypad_tick();
}
#elif defined(__AVR_ATmega32__)
ISR(TIMER0_COMP_vect)
{
    keypad_tick();
}
#endif

int main(void)
{
    uart_init();
    keypad_init();
    timer0_init_5ms();
    sei();

    uart_puts("avr-keypad demo ready\r\n");

    char last_reported = KEYPAD_KEY_NONE;
    while (1) {
        char current = keypad_get_key();
        if (current != last_reported) {
            if (current != KEYPAD_KEY_NONE) {
                uart_write(current);
                uart_write('\r');
                uart_write('\n');
            }
            last_reported = current;
        }
    }
}
