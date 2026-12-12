#ifndef STACKALLOC_H
#define STACKALLOC_H

/**
 * @file StackAlloc.h
 * @brief Abstract interface for fixed-capacity static memory allocators.
 *
 * Stacky - A lightweight container library for embedded projects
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

#include "Platform.h"

class StackAlloc_Fixtures;

namespace Stacky {
    /**
     * @brief Abstract interface for a fixed-size block allocator.
     *
     * Allows passing allocators of different capacities by pointer or reference
     * without exposing the template `Capacity` parameter.
     *
     * @tparam Item The type of object managed by the allocator.
     */
    template <class Item>
    struct IStackAlloc {
#ifndef STACKY_NO_VIRTUAL_DTOR
        virtual ~IStackAlloc() = default;
#endif

        /**
         * @brief Returns the number of unallocated blocks currently available.
         * @return uint16_t Number of free slots remaining.
         */
        virtual uint16_t Available() = 0;

        /**
         * @brief Allocates a single block from the pool.
         * @return Item* Pointer to the allocated block, or `nullptr` if the pool is full.
         */
        virtual Item* Alloc() = 0;

        /**
         * @brief Returns a previously allocated block back to the pool.
         * @param item_ptr Pointer to the block to free.
         */
        virtual void Free(Item* item_ptr) = 0;
    };

    /**
     * @brief Static, deterministic $O(1)$ pool allocator backed by stack/static memory.
     *
     * Manages a contiguous array of `Capacity` elements without heap fragmentation
     * or dynamic memory allocation (`new`/`malloc`). Uses a circular index ring
     * (`m_next_block`) to track free slots in constant time.
     *
     * @tparam Item     The type of element stored in each block. Must be default-constructible.
     * @tparam Capacity Maximum number of elements the allocator can hold simultaneously.
     */
    template <class Item, uint16_t Capacity>
    class StackAlloc : public IStackAlloc<Item> {
        friend class ::StackAlloc_Fixtures;
    public:
        /**
         * @brief Constructs the allocator and initializes the internal free-block index table.
         * @complexity O(Capacity)
         */
        StackAlloc() {
            for (uint16_t index = 0; index < Capacity; ++index) {
                m_next_block[index] = index;
            }
        }

        /**
         * @brief Gets the number of remaining free slots.
         * @return uint16_t Number of items that can still be allocated (`Capacity - m_allocated`).
         * @complexity O(1)
         */
        uint16_t Available() override {
            return Capacity - m_allocated;
        }

        /**
         * @brief Allocates one `Item` slot from the internal pool.
         *
         * @note This method returns raw storage from the pre-constructed array `m_blocks`.
         *       It does **not** invoke placement `new` or reset object state.
         *
         * @return Item* Pointer to a free `Item` slot, or `nullptr` if `Available() == 0`.
         * @complexity O(1)
         */
        Item* Alloc() override {
            if (Capacity == m_allocated) {
                return nullptr;
            }

            uint16_t block_ptr = m_next_block[m_alloc_ptr];
            Advance(m_alloc_ptr);
            m_allocated++;

            return &m_blocks[block_ptr];
        }

        /**
         * @brief Frees a previously allocated `Item` slot back into the pool.
         *
         * @warning **Undefined Behavior (UB)** occurs if:
         *          - `item_ptr` is `nullptr` or does not point to an element inside `m_blocks`.
         *          - `item_ptr` is freed more than once (double-free).
         *          - `Free()` is called when no blocks are currently allocated (`m_allocated == 0`).
         *
         * @note Does **not** invoke the `Item` destructor.
         * @param item_ptr Valid pointer previously returned by `Alloc()`.
         * @complexity O(1)
         */
        void Free(Item* item_ptr) override {
            // WARN: UB if free twice or more
            uint16_t index = item_ptr - &m_blocks[0];

            if (m_free_ptr != index) {
                uint16_t tmp = m_next_block[index];

                m_next_block[index] = m_next_block[m_free_ptr];
                m_next_block[m_free_ptr] = tmp;
            }

            Advance(m_free_ptr);
            m_allocated--;
        }

    private:
        uint16_t m_allocated = 0;           ///< Current count of active allocations.
        uint16_t m_alloc_ptr = 0;           ///< Ring cursor pointing to the next available index in `m_next_block`.
        uint16_t m_free_ptr = 0;            ///< Ring cursor pointing to the next reclamation slot in `m_next_block`.
        uint16_t m_next_block[Capacity]{ 0 }; ///< Indirection table mapping ring positions to `m_blocks` indices.
        Item m_blocks[Capacity]{};          ///< Pre-allocated storage array for items.

        /**
         * @brief Increments a ring cursor modulo `Capacity`.
         * @param ptr Reference to the cursor to advance.
         */
        inline static void Advance(uint16_t& ptr) {
            if (Capacity > ++ptr) {
                return;
            }

            ptr = 0;
        }
    };
}
#endif
