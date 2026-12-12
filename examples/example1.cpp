#define F_CPU 16000000UL // 16 MHz clock speed (required by delay.h)

#include <avr/io.h>
#include <util/delay.h>

int main(void) {
    UCSR0B = 0;
    DDRD = 0xff;
    PORTD = 0xaa;

    while (1) {
        PORTD = ((PORTD << 1) | (PORTD >> 7));

        
        _delay_ms(500);
    }

    return 0; // Never reached
}