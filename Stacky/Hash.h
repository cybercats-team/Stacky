#ifndef HASH_H
#define HASH_H

/**
 * @file Hash.h
 * @brief FNV-1a 32-bit hash implementation.
 *
 * Stacky - A lightweight container library for embedded projects.
 */

#include "StdInt.h"

class Fnv1a_Fixtures;

namespace Stacky {
    template <typename T> class Hash;

    /**
     * @brief FNV-1a 32-bit hash implementation.
     *
     * Provides internal hashing functions for binary data and null-terminated
     * strings. Binary data is processed by an explicit byte count, while
     * string data is processed until a null terminator or the specified
     * maximum count is reached.
     *
     * This is an internal helper used by the Hash class.
     */
    class Fnv1a {
        template <typename T> friend class Hash;
        friend class Fnv1a_Fixtures;

    private:
        /**
         * @brief FNV-1a 32-bit offset basis.
         *
         * Initial hash value defined by the FNV-1a algorithm.
         */
        static constexpr uint32_t kFnvOffsetBasis = 2166136261U;

        /**
         * @brief FNV-1a 32-bit prime.
         *
         * Multiplication constant applied after incorporating each byte.
         */
        static constexpr uint32_t kFnvPrime = 16777619U;

        /**
         * @brief Calculates the FNV-1a hash of binary data.
         *
         * Processes exactly @p count bytes, including any null bytes.
         *
         * @param first Pointer to the first byte of the input data.
         * @param count Number of bytes to process.
         *
         * @return Calculated 32-bit FNV-1a hash.
         *
         * @pre If @p count is greater than zero, @p first must point to at
         *      least @p count readable bytes.
         */
        static uint32_t HashBytes(const uint8_t* first, uint32_t count);

        /**
         * @brief Calculates the FNV-1a hash of binary data.
         *
         * Processes exactly @p count bytes, including any null bytes.
         * Signed byte values are interpreted as their corresponding
         * unsigned byte values.
         *
         * @param first Pointer to the first byte of the input data.
         * @param count Number of bytes to process.
         *
         * @return Calculated 32-bit FNV-1a hash.
         *
         * @pre If @p count is greater than zero, @p first must point to at
         *      least @p count readable bytes.
         */
        static uint32_t HashBytes(const signed char* first, uint32_t count);

        /**
         * @brief Calculates the FNV-1a hash of a character sequence.
         *
         * Processes characters until a null terminator is encountered
         * or @p count characters have been processed, whichever comes first.
         *
         * @param first Pointer to the first character of the input sequence.
         * @param count Maximum number of characters to process.
         *
         * @return Calculated 32-bit FNV-1a hash.
         *
         * @pre If @p count is greater than zero, @p first must point to
         *      readable characters up to the first null terminator or
         *      @p count characters.
         */
        static uint32_t HashBytes(const char* first, uint32_t count);

        /**
         * @brief Calculates the FNV-1a hash of a null-terminated string.
         *
         * Processes characters until the null terminator is encountered.
         *
         * @param first Pointer to the null-terminated input string.
         *
         * @return Calculated 32-bit FNV-1a hash.
         *
         * @pre @p first must point to a valid null-terminated string.
         */
        static uint32_t HashBytes(const char* first);
    };

    inline uint32_t Fnv1a::HashBytes(
        const uint8_t* first,
        uint32_t count
    ) {
        uint32_t result = kFnvOffsetBasis;

        for (uint32_t next = 0; next < count; ++next) {
            result ^= static_cast<uint32_t>(first[next]);
            result *= kFnvPrime;
        }

        return result;
    }

    inline uint32_t Fnv1a::HashBytes(
        const signed char* first,
        uint32_t count
    ) {
        uint32_t result = kFnvOffsetBasis;

        for (uint32_t next = 0; next < count; ++next) {
            result ^= static_cast<uint8_t>(first[next]);
            result *= kFnvPrime;
        }

        return result;
    }

    inline uint32_t Fnv1a::HashBytes(
        const char* first,
        uint32_t count
    ) {
        uint32_t result = kFnvOffsetBasis;

        for (uint32_t next = 0; next < count; ++next) {
            const char symbol = first[next];

            if ('\0' == symbol) {
                break;
            }

            result ^= static_cast<uint8_t>(symbol);
            result *= kFnvPrime;
        }

        return result;
    }

    inline uint32_t Fnv1a::HashBytes(const char* first) {
        uint32_t result = kFnvOffsetBasis;
        char symbol = 0;

        for (uint32_t next = 0; '\0' != (symbol = first[next]); ++next) {
            result ^= static_cast<uint8_t>(symbol);
            result *= kFnvPrime;
        }

        return result;
    }
}

#endif