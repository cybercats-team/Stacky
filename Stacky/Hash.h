
#ifndef HASH_H
#define HASH_H

/**
 * @file Hash.h
 * @brief FNV-1a 32-bit hash implementation.
 *
 * Stacky - A lightweight container library for embedded projects
 * Copyright (C) 2026 cybercats-team <alexcyberneticist@gmail.com>.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "Platform.h"

class Fnv1a_Fixtures;

namespace Stacky {
    template <typename T> struct Hash;
    template <typename T> struct DefaultHashImpl;

    /**
     * @brief FNV-1a 32-bit hash implementation.
     *
     * Provides internal hashing functions for binary data, character
     * sequences, and floating-point values.
     *
     * Binary data is processed by an explicit byte count. Character
     * sequences are processed until a null terminator or the specified
     * maximum count is reached. Floating-point values are normalized
     * to ensure positive and negative zero produce identical hashes.
     *
     * This is an internal helper used by Hash and DefaultHashImpl.
     */
    class Fnv1a {
        template <typename T> friend struct Hash;
        template <typename T> friend struct DefaultHashImpl;
        friend class ::Fnv1a_Fixtures;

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
         * The null terminator is not included in the resulting hash.
         * A null character within the sequence terminates hashing.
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
         * The null terminator is not included in the resulting hash.
         *
         * @param first Pointer to the null-terminated input string.
         *
         * @return Calculated 32-bit FNV-1a hash.
         *
         * @pre @p first must point to a valid null-terminated string.
         */
        static uint32_t HashBytes(const char* first);

        /**
         * @brief Calculates the FNV-1a hash of floating-point values.
         *
         * Processes exactly @p count values. Each value is processed using
         * its object representation after normalizing negative zero to
         * positive zero.
         *
         * @param first Pointer to the first floating-point value.
         * @param count Number of values to process.
         *
         * @return Calculated 32-bit FNV-1a hash.
         *
         * @pre If @p count is greater than zero, @p first must point to at
         *      least @p count readable values.
         */
        static uint32_t HashBytes(const float_t* first, uint32_t count);

        /**
         * @brief Calculates the FNV-1a hash of double-precision values.
         *
         * Processes exactly @p count values. Each value is processed using
         * its object representation after normalizing negative zero to
         * positive zero.
         *
         * @param first Pointer to the first double-precision value.
         * @param count Number of values to process.
         *
         * @return Calculated 32-bit FNV-1a hash.
         *
         * @pre If @p count is greater than zero, @p first must point to at
         *      least @p count readable values.
         */
        static uint32_t HashBytes(const double_t* first, uint32_t count);

        /**
         * @brief Processes binary data using the FNV-1a algorithm.
         *
         * Continues hashing from an existing hash value.
         *
         * @param in Initial hash value.
         * @param first Pointer to the first byte of the input data.
         * @param count Number of bytes to process.
         *
         * @return Updated 32-bit FNV-1a hash.
         */
        inline static uint32_t DefaultImpl(
            uint32_t in,
            const uint8_t* first,
            uint32_t count
        );
    };

    /**
     * @brief Default implementation of object hashing.
     *
     * Calculates a hash using the raw object representation of a value.
     *
     * For arrays, processes the complete object representation of all
     * elements.
     *
     * This implementation does not inspect object types or their members.
     * Padding bytes, pointer representations, and platform-specific object
     * representations are included in the resulting hash.
     *
     * User-defined structures should provide a custom Hash specialization
     * whenever hashing their raw object representation is not appropriate.
     *
     * The caller is responsible for ensuring that the default hashing
     * behavior is suitable for the type being hashed.
     *
     * @tparam T Type of the object to hash.
     */
    template <typename T>
    struct DefaultHashImpl {
        /**
         * @brief Calculates the hash of an object's representation.
         *
         * @param value Object to hash.
         *
         * @return Calculated 32-bit FNV-1a hash.
         */
        uint32_t operator()(const T& value) const noexcept {
            return Fnv1a::HashBytes(
                reinterpret_cast<const uint8_t*>(&value),
                sizeof(T)
            );
        }

        /**
         * @brief Calculates the hash of an array's object representation.
         *
         * Processes all elements, including any zero-valued elements.
         *
         * @tparam N Number of array elements.
         * @param value Array to hash.
         *
         * @return Calculated 32-bit FNV-1a hash.
         */
        template <uint32_t N>
        uint32_t operator()(const T(&value)[N]) const noexcept {
            return Fnv1a::HashBytes(
                reinterpret_cast<const uint8_t*>(value),
                static_cast<uint32_t>(N * sizeof(T))
            );
        }
    };

    /**
     * @brief Calculates the hash of a value.
     *
     * Uses DefaultHashImpl to hash the object's raw representation.
     *
     * Types requiring hashing semantics different from raw object
     * representation should provide an explicit Hash specialization.
     *
     * @tparam T Type of the value to hash.
     */
    template <typename T>
    struct Hash {
        /**
         * @brief Calculates the hash of a value.
         *
         * @param value Value to hash.
         *
         * @return Calculated 32-bit FNV-1a hash.
         */
        uint32_t operator()(const T& value) const noexcept {
            return DefaultHashImpl<T>{}(value);
        }

        /**
         * @brief Calculates the hash of an array.
         *
         * @tparam N Number of array elements.
         * @param value Array to hash.
         *
         * @return Calculated 32-bit FNV-1a hash.
         */
        template <uint32_t N>
        uint32_t operator()(const T(&value)[N]) const noexcept {
            return DefaultHashImpl<T>{}(value);
        }
    };

    /**
     * @brief Character hashing specialization.
     *
     * Individual characters are hashed using their object representation.
     * Character arrays are treated as null-terminated strings.
     *
     * Array hashing stops at the first null character or the array boundary,
     * whichever comes first. The null terminator is not included.
     */
    template <>
    struct Hash<char> {
        /**
         * @brief Calculates the hash of a character.
         *
         * @param value Character to hash.
         *
         * @return Calculated 32-bit FNV-1a hash.
         */
        uint32_t operator()(const char& value) const noexcept {
            return DefaultHashImpl<char>{}(value);
        }

        /**
         * @brief Calculates the hash of a character array.
         *
         * Processes characters until a null terminator is encountered
         * or the array boundary is reached.
         *
         * @tparam N Number of array elements.
         * @param value Character array to hash.
         *
         * @return Calculated 32-bit FNV-1a hash.
         */
        template <uint32_t N>
        uint32_t operator()(const char(&value)[N]) const noexcept {
            return Fnv1a::HashBytes(value, N);
        }
    };

    /**
     * @brief Null-terminated string hashing specialization.
     *
     * Hashes characters until the first null terminator.
     * The null terminator is not included in the resulting hash.
     */
    template <>
    struct Hash<const char*> {
        /**
         * @brief Calculates the hash of a null-terminated string.
         *
         * @param value Pointer to the null-terminated string.
         *
         * @return Calculated 32-bit FNV-1a hash.
         *
         * @pre @p value must point to a valid null-terminated string.
         */
        uint32_t operator()(const char* value) const noexcept {
            return Fnv1a::HashBytes(value);
        }
    };

    /**
     * @brief Float hashing specialization.
     *
     * Normalizes negative zero to positive zero before hashing.
     * This ensures that equal positive and negative zero values produce
     * identical hashes.
     *
     * Floating-point arrays are processed element by element.
     */
    template <>
    struct Hash<float_t> {
        /**
         * @brief Calculates the hash of a floating-point value.
         *
         * @param value Value to hash.
         *
         * @return Calculated 32-bit FNV-1a hash.
         */
        uint32_t operator()(const float_t& value) const noexcept {
            return Fnv1a::HashBytes(&value, 1);
        }

        /**
         * @brief Calculates the hash of a floating-point array.
         *
         * @tparam N Number of array elements.
         * @param value Array to hash.
         *
         * @return Calculated 32-bit FNV-1a hash.
         */
        template <uint32_t N>
        uint32_t operator()(const float_t(&value)[N]) const noexcept {
            return Fnv1a::HashBytes(value, N);
        }
    };

    /**
     * @brief Double-precision floating-point hashing specialization.
     *
     * Normalizes negative zero to positive zero before hashing.
     * This ensures that equal positive and negative zero values produce
     * identical hashes.
     *
     * Floating-point arrays are processed element by element.
     */
    template <>
    struct Hash<double_t> {
        /**
         * @brief Calculates the hash of a double-precision value.
         *
         * @param value Value to hash.
         *
         * @return Calculated 32-bit FNV-1a hash.
         */
        uint32_t operator()(const double_t& value) const noexcept {
            return Fnv1a::HashBytes(&value, 1);
        }

        /**
         * @brief Calculates the hash of a double-precision array.
         *
         * @tparam N Number of array elements.
         * @param value Array to hash.
         *
         * @return Calculated 32-bit FNV-1a hash.
         */
        template <uint32_t N>
        uint32_t operator()(const double_t(&value)[N]) const noexcept {
            return Fnv1a::HashBytes(value, N);
        }
    };

    inline uint32_t Fnv1a::HashBytes(
        const uint8_t* first,
        uint32_t count
    ) {
        return DefaultImpl(kFnvOffsetBasis, first, count);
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

    inline uint32_t Fnv1a::HashBytes(
        const float_t* first,
        uint32_t count
    ) {
        uint32_t result = kFnvOffsetBasis;

        for (uint32_t next = 0; next < count; ++next) {
            const float_t safe_value =
                static_cast<float_t>(0) == first[next]
                ? static_cast<float_t>(0)
                : first[next];

            result = DefaultImpl(
                result,
                reinterpret_cast<const uint8_t*>(&safe_value),
                sizeof(float_t)
            );
        }

        return result;
    }

    inline uint32_t Fnv1a::HashBytes(
        const double_t* first,
        uint32_t count
    ) {
        uint32_t result = kFnvOffsetBasis;

        for (uint32_t next = 0; next < count; ++next) {
            const double_t safe_value =
                static_cast<double_t>(0) == first[next]
                ? static_cast<double_t>(0)
                : first[next];

            result = DefaultImpl(
                result,
                reinterpret_cast<const uint8_t*>(&safe_value),
                sizeof(double_t)
            );
        }

        return result;
    }

    inline uint32_t Fnv1a::DefaultImpl(
        uint32_t in,
        const uint8_t* first,
        uint32_t count
    ) {
        uint32_t result = in;

        for (uint32_t next = 0; next < count; ++next) {
            result ^= static_cast<uint32_t>(first[next]);
            result *= kFnvPrime;
        }

        return result;
    }
}

#endif
