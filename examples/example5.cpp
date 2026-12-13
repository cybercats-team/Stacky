/**
 * @file
 * @brief Displays Morse-code bit patterns using LEDs connected to PORTD.
 *
 * Each supported character is represented by an 8-bit Morse-code pattern:
 * - 1 represents a dot.
 * - 11 represents a dash.
 * - 0 separates Morse symbols.
 *
 * Patterns are padded with trailing zeros to occupy exactly 8 bits.
 * Only characters whose Morse representation fits into 8 bits are supported.
 */

 /**
  * @brief CPU clock frequency used by AVR delay utilities.
  *
  * Must match the actual hardware clock configuration.
  */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

  /**
   * @brief Enables reversed mapping between pattern bits and LED pins.
   *
   * When defined, the most significant bit is mapped to PD0 and the least
   * significant bit to PD7. Otherwise, the mapping is reversed.
   */
#define STACKY_EXAMPLE5_REVERSE_BITS

#include <avr/io.h>
#include <stdint.h>
#include <util/delay.h>

#include <Stacky/Global.h>
#include <Stacky/HashMap.h>
#include <Stacky/StackAlloc.h>

   /**
    * @brief Provides Morse-code patterns for a predefined text message.
    *
    * Maintains a lookup table mapping supported characters to their
    * 8-bit Morse-code representations and provides sequential access to them.
    *
    * @note The message must contain only characters registered in the lookup
    *       table. Unsupported characters result in invalid HashMap access.
    *
    * @note Space is represented by 0x00.
    */
class Telegraph {
public:
    /**
     * @brief Constructs the Morse-code lookup table.
     *
     * Registers all supported characters and their corresponding
     * 8-bit Morse-code representations.
     *
     * The allocator provides storage for 20 entries:
     * 19 supported letters and one space character.
     */
    Telegraph() : m_currentLetter(kMessage) {
        m_map.Emplace('A', 0xB0);
        m_map.Emplace('B', 0xD5);
        m_map.Emplace('D', 0xD4);
        m_map.Emplace('E', 0x80);
        m_map.Emplace('F', 0xAD);
        m_map.Emplace('G', 0xDA);
        m_map.Emplace('H', 0xAA);
        m_map.Emplace('I', 0xA0);
        m_map.Emplace('K', 0xD6);
        m_map.Emplace('L', 0xB5);
        m_map.Emplace('M', 0xD8);
        m_map.Emplace('N', 0xD0);
        m_map.Emplace('O', 0xDB);
        m_map.Emplace('R', 0xB4);
        m_map.Emplace('S', 0xA8);
        m_map.Emplace('T', 0xC0);
        m_map.Emplace('U', 0xAC);
        m_map.Emplace('V', 0xAB);
        m_map.Emplace('W', 0xB6);

        // A space produces an empty LED pattern.
        m_map.Emplace(' ', 0x00);
    }

    /**
     * @brief Gets the Morse-code pattern for the current message character.
     *
     * @return The corresponding 8-bit Morse-code representation.
     *
     * @note The current character must be present in the lookup table.
     */
    operator uint8_t() {
        return m_map[*m_currentLetter];
    }

    /**
     * @brief Advances to the next character in the message.
     *
     * Restarts from the beginning when the end of the message is reached.
     */
    void NextLetter() {
        ++m_currentLetter;

        if ('\0' == *m_currentLetter) {
            m_currentLetter = kMessage;
        }
    }

private:
    /**
     * @brief Provides storage for hash map bucket-list nodes.
     *
     * Capacity is 20 nodes: one for each supported letter and one for space.
     */
    Stacky::StackAlloc<
        Stacky::IHashMap<char, uint8_t>::BucketListItem,
        20
    > m_alloc{};

    /**
     * @brief Maps characters to their Morse-code patterns.
     *
     * Uses 10 fixed buckets and the externally supplied node allocator.
     */
    Stacky::HashMap<char, uint8_t, 10> m_map{ m_alloc };

    /**
     * @brief Text message to be transmitted.
     *
     * Contains only characters supported by the Morse-code lookup table.
     */
    const char* const kMessage =
        "A BRAVE KNIGHT WALKS THROUGH FOG AND FINDS LUMINOUS STARS";

    /**
     * @brief Pointer to the character currently being transmitted.
     *
     * Advances through @ref kMessage and wraps back to its beginning
     * when the terminating null character is reached.
     */
    const char* m_currentLetter;
};

/**
 * @brief Displays an 8-bit Morse-code pattern using LEDs connected to PORTD.
 *
 * Processes the pattern one bit at a time:
 * - A single set bit represents a dot.
 * - Two adjacent set bits represent a dash. Both corresponding LEDs
 *   are illuminated simultaneously.
 * - Zero bits separate Morse symbols.
 *
 * Each processed dot, dash, or zero bit is followed by a 150 ms delay.
 *
 * @param pattern The 8-bit Morse-code pattern to display.
 *
 * @note The bit-to-pin mapping depends on
 *       STACKY_EXAMPLE5_REVERSE_BITS:
 *       - Defined: MSB maps to PD0, LSB maps to PD7.
 *       - Undefined: LSB maps to PD7, MSB maps to PD0.
 *
 * @note PORTD is cleared before displaying the pattern.
 *       All eight PORTD pins must be configured as outputs.
 */
void DisplayMorsePattern(uint8_t pattern) {
    // Turn off all LEDs before displaying the next pattern.
    PORTD = 0U;

#ifdef STACKY_EXAMPLE5_REVERSE_BITS
    // Map the most significant input bit to PD0.
    uint8_t input_mask = 0x80U;
    uint8_t output_mask = 0x01U;
#else
    // Map the least significant input bit to PD7.
    uint8_t input_mask = 0x01U;
    uint8_t output_mask = 0x80U;
#endif

    // Process all eight bits and progressively build the LED pattern.
    for (uint8_t bit = 0U; bit < 8U; ++bit) {
        if ((pattern & input_mask) != 0U) {
            uint8_t led_mask = output_mask;

            // Two consecutive 1 bits represent a dash.
            // Turn on both corresponding LEDs simultaneously.
            if (bit < 7U) {
#ifdef STACKY_EXAMPLE5_REVERSE_BITS
                const uint8_t next_input_mask = input_mask >> 1;
                const uint8_t next_output_mask = output_mask << 1;
#else
                const uint8_t next_input_mask = input_mask << 1;
                const uint8_t next_output_mask = output_mask >> 1;
#endif

                if ((pattern & next_input_mask) != 0U) {
                    led_mask |= next_output_mask;

                    // Skip the second bit because it has already been processed.
                    input_mask = next_input_mask;
                    output_mask = next_output_mask;
                    ++bit;
                }
            }

            // Set one or two LEDs in the same PORTD update.
            PORTD |= led_mask;
        }

        // Wait once per dot, dash, or zero bit.
        _delay_ms(150);

#ifdef STACKY_EXAMPLE5_REVERSE_BITS
        // Move from MSB to LSB and from PD0 to PD7.
        input_mask >>= 1;
        output_mask <<= 1;
#else
        // Move from LSB to MSB and from PD7 to PD0.
        input_mask <<= 1;
        output_mask >>= 1;
#endif
    }
}

/**
 * @brief AVR application entry point.
 *
 * Initializes the LED output pins and continuously transmits the predefined
 * message using Morse-code patterns.
 *
 * Each character is converted to its corresponding 8-bit pattern and
 * displayed using @ref DisplayMorsePattern. After the pattern has been
 * processed, the LEDs retain their final state for 750 ms before the next
 * character is transmitted.
 *
 * @return Application exit status (the function never returns).
 *
 * @note USART0 RX and TX are disabled to release PD0 and PD1 from
 *       peripheral control.
 * @note Telegraph and its allocator use static storage through Stacky::Global.
 */
int main(void) {
    // Use static storage for Telegraph and its allocator.
    auto& telegraph = Stacky::Global<Telegraph>::Get();

    // Disable USART0 RX and TX to release PD0 and PD1 from peripheral control.
    UCSR0B = 0U;

    // Configure all eight pins of PORTD as outputs.
    DDRD = 0xFFU;

    for (;;) {
        // Retrieve and display the current character's Morse-code pattern.
        DisplayMorsePattern(telegraph);

        // Keep the completed LED pattern visible for 750 ms.
        _delay_ms(750);

        // Advance to the next character.
        telegraph.NextLetter();
    }
}