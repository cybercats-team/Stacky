#define F_CPU 16000000UL // 16 MHz external crystal clock frequency (required by <util/delay.h>)

#include <avr/io.h>
#include <util/delay.h>

#include <Stacky/Array.h>
#include <Stacky/Global.h>

/**
 * @brief Controls an 8-LED "Knight Rider" / bounce animation across an 8-bit port.
 *
 * Uses a fixed-capacity Stacky::Array<bool, 8> to track active LED states and
 * converts the boolean buffer into a bitmask suitable for direct register writes.
 * 
 * Stacky - A lightweight container library for embedded projects
 * Copyright (C) 2026  cybercats-team <alexcyberneticist@gmail.com>.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
class Bounce {
public:
    /**
     * @brief Initializes the LED buffer with a single active LED at index 0 (LSB).
     */
    Bounce() {
        for (uint8_t index = 0; index < 8; ++index) {
            m_array.PushBack(0 == index);
        }
    }

    /**
     * @brief Advances the animation by one frame, reversing direction at either edge.
     */
    void NextTick() {
        // Reverse traversal direction when hitting the upper (bit 7) or lower (bit 0) boundary
        if (7 == m_index && 1 == m_direction) {
            m_direction = -1;
        }
        else if (0 == m_index && -1 == m_direction) {
            m_direction = 1;
        }

        // Clear current LED, advance cursor, and illuminate the next LED
        m_array[m_index] = false;
        m_index += m_direction;
        m_array[m_index] = true;
    }

    /**
     * @brief Packs the 8 boolean LED states into an 8-bit port bitmask.
     * @return Bitmask where bit N corresponds to m_array[N] (ready for PORTD).
     */
    operator uint8_t() const {
        uint8_t result = 0;

        for (uint8_t index = 0; index < 8; ++index) {
            if (m_array[index]) {
                result |= static_cast<uint8_t>(1U << index);
            }
        }

        return result;
    }

private:
    Stacky::Array<bool, 8> m_array{};   // Static 8-element LED state buffer (no heap allocation)
    uint8_t                m_index = 0; // Active LED position [0..7]
    int8_t                 m_direction = 1; // Step direction (+1 toward MSB, -1 toward LSB)
};

int main(void) {
    // Obtain static singleton instance via Stacky::Global (avoids dynamic heap allocation)
    auto& bounce = Stacky::Global<Bounce>::Get();

    // Disable USART0 transmitter/receiver so PD0 (RXI) and PD1 (TXI) operate as standard GPIO pins
    UCSR0B = 0;

    // Configure all 8 pins of Port D (PD0..PD7 / Arduino Digital Pins 0..7) as outputs
    DDRD = 0xFF;

    while (1) {
        PORTD = bounce;    // Drive all 8 LEDs simultaneously via implicit uint8_t conversion
        _delay_ms(500);    // Hold current frame for 500 ms
        bounce.NextTick(); // Compute next LED position
    }

    return 0; // Never reached on bare-metal firmware
}
