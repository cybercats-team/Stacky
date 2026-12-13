#define F_CPU 16000000UL // CPU clock frequency (must match the hardware clock configuration)

#include <avr/io.h>
#include <stdint.h>
#include <util/delay.h>

#include <Stacky/Global.h>
#include <Stacky/StackAlloc.h>

/**
 * @file main.cpp
 * @brief Demonstrates Stacky::StackAlloc using an LED allocation visualizer.
 *
 * Stacky - A lightweight container library for embedded projects.
 *
 * Copyright (C) 2026 cybercats-team <alexcyberneticist@gmail.com>.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

 /**
  * @brief 16-bit linear-feedback shift register pseudo-random generator.
  *
  * Uses ADC noise from an unconnected ADC0 input to initialize its state.
  * Subsequent values are generated using a right-shifting LFSR with
  * the feedback polynomial represented by 0xB400.
  *
  * @note The generator is not cryptographically secure.
  * @note ADC0 should be left unconnected during initialization.
  *
  * @see https://en.wikipedia.org/wiki/Linear-feedback_shift_register
  */
class Lfsr16 {
public:
    /**
     * @brief Initializes the generator using ADC noise.
     */
    Lfsr16()
        : m_state(SeedFromADC()) {}

    /**
     * @brief Generates the next pseudo-random value.
     *
     * @return Next 16-bit LFSR state.
     */
    uint16_t Next() {
        const bool lsb = (m_state & 1u) != 0;

        m_state >>= 1;

        if (lsb) {
            m_state ^= 0xB400u;
        }

        return m_state;
    }

private:
    /**
     * @brief Generates an initial seed using ADC noise.
     *
     * Samples the least significant bit of 16 ADC conversions
     * from an unconnected ADC0 input.
     *
     * @return Nonzero 16-bit seed.
     */
    static uint16_t SeedFromADC() {
        // AVcc reference, ADC0 input.
        ADMUX = _BV(REFS0);

        // Enable ADC, prescaler = 128 (125 kHz at 16 MHz).
        ADCSRA = _BV(ADEN) | _BV(ADPS2) | _BV(ADPS1) | _BV(ADPS0);

        // Discard the first conversion.
        ADCSRA |= _BV(ADSC);
        while (ADCSRA & _BV(ADSC)) {}

        uint16_t seed = 0;

        // Collect 16 bits from ADC noise.
        for (uint8_t i = 0; i < 16; ++i) {
            ADCSRA |= _BV(ADSC);
            while (ADCSRA & _BV(ADSC)) {}

            seed = static_cast<uint16_t>((seed << 1) | (ADC & 1u));
        }

        // Disable ADC.
        ADCSRA &= static_cast<uint8_t>(~_BV(ADEN));

        // An LFSR must never have an all-zero state.
        return seed != 0 ? seed : 0xACE1u;
    }

    /** Current LFSR state. */
    uint16_t m_state;
};

/**
 * @brief Demonstrates fixed-capacity allocation and deallocation.
 *
 * Manages an eight-element Stacky::StackAlloc pool and exposes its
 * current allocation state as an 8-bit mask.
 *
 * Each bit represents one allocator slot:
 * - 1: The slot is allocated.
 * - 0: The slot is available.
 *
 * Each animation tick randomly selects one of two operations:
 * - Allocate a new element.
 * - Free an existing element.
 *
 * The resulting bitmask can be written directly to an AVR GPIO port
 * to visualize the allocator state using LEDs.
 *
 * @note The first pool element is allocated during construction and
 *       serves as the base address for calculating slot indices.
 */
class AllocationVisualizer {
public:
    /**
     * @brief Constructs the allocation visualizer.
     *
     * Allocates the first pool element and initializes the allocation
     * mask accordingly.
     *
     * The initial allocation is expected to succeed because the pool
     * is empty and has a fixed capacity of kCapacity elements.
     */
    AllocationVisualizer() {
        m_start = m_alloc.Alloc();
        m_allocated = 1;
        m_memory = 0x01;
    }

    /**
     * @brief Advances the allocation simulation by one tick.
     *
     * Randomly selects between allocation and deallocation.
     * If allocation fails because the pool is full, no changes are made.
     * If deallocation is selected while the pool is empty, no changes
     * are made.
     */
    void NextTick() {
        uint16_t rnd = m_rnd.Next();

        // Randomly choose between allocation and deallocation.
        if ((rnd & 0x8000u) != 0) {
            uint8_t* new_alloc = m_alloc.Alloc();

            // Nothing to do if the pool is full.
            if (nullptr == new_alloc) {
                return;
            }

            // Calculate the index of the newly allocated element.
            const uint8_t allocated_cell =
                static_cast<uint8_t>(new_alloc - m_start);

            // Mark the corresponding slot as occupied.
            m_memory |= static_cast<uint8_t>(1U << allocated_cell);
            ++m_allocated;

            return;
        }

        // Nothing to free if the pool is empty.
        if (0 == m_allocated) {
            return;
        }

        // Select an allocated element using a pseudo-random index.
        rnd = m_rnd.Next();

        const uint8_t cell_to_free = static_cast<uint8_t>(
            (static_cast<uint32_t>(rnd) * m_allocated) / 0x10000UL
            );

        // Count allocated elements while traversing the pool.
        uint8_t cells_visited = 0;

        for (uint8_t index = 0; index < kCapacity; ++index) {
            const uint8_t mask = static_cast<uint8_t>(1U << index);

            // Skip available slots.
            if (0 == (m_memory & mask)) {
                continue;
            }

            // Find and free the selected allocated element.
            if (cell_to_free == cells_visited++) {
                m_alloc.Free(m_start + index);

                // Mark the corresponding slot as available.
                m_memory ^= mask;
                m_allocated--;

                break;
            }
        }
    }

    /**
     * @brief Converts the allocation state to an 8-bit mask.
     *
     * @return Bitmask representing the current allocation state.
     */
    operator uint8_t() const {
        return m_memory;
    }

private:
    /** Number of elements in the allocation pool. */
    static const uint8_t kCapacity = 8;

    /** Fixed-capacity allocator managing kCapacity elements. */
    Stacky::StackAlloc<uint8_t, kCapacity> m_alloc{};

    /** Linear-feedback shift register pseudo-random generator. */
    Lfsr16 m_rnd{};

    /** Number of currently allocated elements. */
    uint8_t m_allocated = 0;

    /** Bitmask representing the allocation state. */
    uint8_t m_memory = 0;

    /**
     * Base address of the allocator's storage.
     *
     * Used to calculate element indices and retrieve elements
     * by their corresponding bit positions.
     */
    uint8_t* m_start = nullptr;
};

/**
 * @brief AVR application entry point.
 *
 * Uses Stacky::Global to obtain a statically allocated
 * AllocationVisualizer instance and displays its allocation
 * state on PORTD.
 *
 * Each LED represents one slot in the allocator's pool.
 *
 * @return This function never returns during normal operation.
 */
int main(void) {
    // Obtain the statically allocated visualizer instance.
    // No dynamic heap allocation is involved.
    auto& visualizer = Stacky::Global<AllocationVisualizer>::Get();

    // Disable USART0 so PD0 and PD1 can be used as GPIO pins.
    UCSR0B = 0;

    // Configure all eight pins of Port D as outputs.
    DDRD = 0xFF;

    while (1) {
        PORTD = visualizer;       // Display the current allocation state.
        _delay_ms(500);           // Hold the current state for 500 ms.
        visualizer.NextTick();    // Perform the next allocation operation.
    }

    return 0; // Never reached in normal bare-metal operation.
}