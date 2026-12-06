#ifndef HASH_H
#define HASH_H

#include "StdInt.h"

namespace Stacky {
    template <typename T> class Hash;
    
    class Fnv1a {
        template <typename T> friend class Hash;
    private:
        static uint32_t HashBytes(const uint8_t* first, uint32_t count);
    };

    inline uint32_t Fnv1a::HashBytes(const uint8_t* first, uint32_t count) {
        constexpr uint32_t fnv_offset_basis = 2166136261U;
        constexpr uint32_t fnv_prime = 16777619U;

        uint32_t result = fnv_offset_basis;
        for (uint32_t next = 0; next < count; ++next) {
            // fold in another byte
            result ^= static_cast<uint32_t>(first[next]);
            result *= fnv_prime;
        }

        return result;
    }
}

#endif
