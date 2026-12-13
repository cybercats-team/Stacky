#define F_CPU 16000000UL // 16 MHz external crystal clock frequency (required by <util/delay.h>)

#include <avr/io.h>
#include <util/delay.h>

#include <Stacky/ArrayView.h>
#include <Stacky/Global.h>

 /**
  * @brief Generates an inward-outward LED bar pulse animation.
  *
  * The animation operates on an 8-bit LED bar:
  * - During the inward phase, LEDs are turned on in pairs, starting
  *   from both ends and progressing toward the center.
  * - During the outward phase, LEDs are turned off in pairs, starting
  *   from the center and progressing toward both ends.
  *
  * The current animation frame can be obtained through an implicit
  * conversion to uint8_t, making it convenient to write directly
  * to an AVR GPIO port.
  *
  * Stacky::ArrayView is used to manage the active LED region without
  * dynamic memory allocation.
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
class Pulsar {
public:
    /**
     * @brief Animation direction.
     */
    enum class Direction {
        /** Grow the active region from both ends toward the center. */
        kInward,

        /** Shrink the active region from the center toward both ends. */
        kOutward
    };

    /**
     * @brief Constructs the animation in its initial state.
     *
     * Initializes the backing storage with all LEDs turned off.
     */
    Pulsar() {
        __builtin_memset(m_array_mem, 0, 8);
    }

    /**
     * @brief Advances the animation by one frame.
     *
     * Switches between inward and outward phases when the active
     * region reaches its maximum or minimum size.
     */
    void NextTick() {
        if (Direction::kInward == m_direction && 8 == m_array.Size()) {
            m_direction = Direction::kOutward;
        }
        else if (Direction::kOutward == m_direction && 0 == m_array.Size()) {
            m_direction = Direction::kInward;
        }

        switch (m_direction) {
        case Direction::kInward:
            m_array.PushFront(true);
            m_array.PushBack(true);
            break;

        case Direction::kOutward:
            m_array.Front() = false;
            m_array.Back() = false;
            m_array.PopFront();
            m_array.PopBack();
            break;
        }
    }

    /**
     * @brief Gets the current animation frame as an 8-bit value.
     *
     * Each bit represents the state of the corresponding LED:
     * - 1: LED on.
     * - 0: LED off.
     *
     * The least significant bit corresponds to the first LED.
     *
     * @return Bitmask representing the current LED states.
     */
    operator uint8_t() const {
        uint8_t result = 0;

        for (uint8_t index = 0; index < 8; ++index) {
            if (m_array_mem[index]) {
                result |= static_cast<uint8_t>(1U << index);
            }
        }

        return result;
    }

private:
    /** Circular view of the currently active LED region. */
    Stacky::ArrayView<bool, 8> m_array{};

    /** Current animation phase. */
    Direction m_direction = Direction::kInward;

    /**
     * Pointer to the underlying array storage.
     *
     * Used to obtain the complete LED state as a bitmask, independently
     * of the logical start position of the circular ArrayView.
     */
    bool* m_array_mem = &m_array.Front();
};

/**
 * @brief AVR application entry point.
 *
 * Uses Stacky::Global to obtain a statically allocated animation
 * instance and displays its frames on PORTD.
 *
 * PD0..PD7 are connected to the eight LEDs.
 *
 * @return This function never returns during normal operation.
 */
int main(void) {
    // Obtain the statically allocated animation instance.
    // No dynamic heap allocation is involved.
    auto& animation = Stacky::Global<Pulsar>::Get();

    // Disable USART0 so PD0 and PD1 can be used as GPIO pins.
    UCSR0B = 0;

    // Configure all eight pins of Port D as outputs.
    DDRD = 0xFF;

    while (1) {
        PORTD = animation;       // Display the current animation frame.
        _delay_ms(500);          // Hold the frame for 500 ms.
        animation.NextTick();    // Advance to the next frame.
    }

    return 0; // Never reached in normal bare-metal operation.
}