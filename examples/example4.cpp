/**
 * @file Example4.cpp
 * @brief Demonstrates a bidirectional LED counter using Stacky::LinkedList.
 *
 * Stores all possible uint8_t values in a statically allocated linked list
 * and traverses the list forward and backward, displaying the current value
 * on PORTD.
 *
 * PD0..PD7 are connected to the eight LEDs.
 *
 * @note The CPU clock must be configured for 16 MHz.
 * @note STACKY_EXAMPLE4_REVERSE_BITS can be enabled when the physical LED
 *       order is reversed relative to the PORTD bit order.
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

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

 // Enable bit reversal for boards with reversed physical LED order.
#define STACKY_EXAMPLE4_REVERSE_BITS

#include <avr/io.h>
#include <stdint.h>
#include <util/delay.h>

#include <Stacky/LinkedList.h>
#include <Stacky/StackAlloc.h>

/**
 * @brief Produces a bidirectional sequence of 8-bit counter values.
 *
 * Uses Stacky::LinkedList to store all 256 possible uint8_t values.
 * The iterator traverses the list from head to tail and then from
 * tail to head, reversing direction at each endpoint.
 *
 * The allocator provides storage for all list nodes without dynamic
 * memory allocation.
 */
class Counter {
public:
    /**
     * @brief Traversal direction.
     */
    enum class Direction : uint8_t {
        kForward,
        kBackward
    };

    /**
     * @brief Initializes the list with all possible uint8_t values.
     *
     * The iterator is positioned at the first element.
     */
    Counter() {
        for (uint16_t index = 0; index < 256U; ++index) {
            m_list.Append(static_cast<uint8_t>(index));
        }

        m_it = m_list.Head();
    }

    /**
     * @brief Advances the counter by one position.
     *
     * Reverses the traversal direction when an endpoint is reached.
     * The endpoint itself is not repeated.
     */
    void NextTick() {
        if (Direction::kForward == m_direction) {
            auto next = m_it.Next();

            if (next) {
                m_it = next;
                return;
            }

            // Reached the tail. Reverse direction and move backward.
            m_direction = Direction::kBackward;
            m_it = m_it.Prev();
            return;
        }

        auto previous = m_it.Prev();

        if (previous) {
            m_it = previous;
            return;
        }

        // Reached the head. Reverse direction and move forward.
        m_direction = Direction::kForward;
        m_it = m_it.Next();
    }

    /**
     * @brief Converts the current counter value to uint8_t.
     *
     * Optionally reverses the bit order to compensate for the physical
     * LED arrangement on the target board.
     *
     * @return Current counter value, optionally with reversed bit order.
     */
    operator uint8_t() {
        uint8_t value = m_it ? *m_it : 0U;

#ifdef STACKY_EXAMPLE4_REVERSE_BITS
        // Swap the upper and lower four-bit groups.
        value = static_cast<uint8_t>(
            ((value & 0xF0U) >> 4) | ((value & 0x0FU) << 4)
        );

        // Swap adjacent two-bit groups.
        value = static_cast<uint8_t>(
            ((value & 0xCCU) >> 2) | ((value & 0x33U) << 2)
        );

        // Swap individual bits.
        value = static_cast<uint8_t>(
            ((value & 0xAAU) >> 1) | ((value & 0x55U) << 1)
        );
#endif

        return value;
    }

private:
    // The allocator must outlive the list that uses it.
    Stacky::StackAlloc<Stacky::ILinkedList<uint8_t>::ListItem, 256> m_alloc{};

    // Stores all 256 possible uint8_t values.
    Stacky::LinkedList<uint8_t> m_list{ m_alloc };

    // Current position in the list.
    Stacky::ILinkedList<uint8_t>::Iterator m_it{};

    // Current traversal direction.
    Direction m_direction{ Direction::kForward };
};

/**
 * @brief AVR application entry point.
 *
 * Configures PORTD as an output port and continuously displays
 * the counter value on the connected LEDs.
 *
 * USART0 is disabled to allow PD0 and PD1 to operate as GPIO pins.
 *
 * @return This function never returns during normal operation.
 */
int main(void) {
    Counter counter{};

    // Disable USART0 RX and TX to release PD0 and PD1 from peripheral control.
    UCSR0B = 0U;

    // Configure all eight pins of PORTD as outputs.
    DDRD = 0xFFU;

    for (;;) {
        // Display the current counter value.
        PORTD = counter;

        // Keep the current LED pattern for 500 ms.
        _delay_ms(500);

        // Advance to the next counter value.
        counter.NextTick();
    }
}