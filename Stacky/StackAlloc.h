#pragma once

/**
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

#include "StdInt.h"

class StackAlloc_Fixtures;

template <class Item>
struct IStackAlloc {
    virtual uint16_t Available() = 0;
    virtual Item* Alloc() = 0;
    virtual void Free(Item* item_ptr) = 0;
};

template <class Item, uint16_t Capacity>
class StackAlloc : public IStackAlloc<Item> {
    friend class StackAlloc_Fixtures;
public:
    StackAlloc() {
        for (uint16_t index = 0; index < Capacity; ++index) {
            m_next_block[index] = index;
        }
    }

    uint16_t Available() override {
        return Capacity - m_allocated;
    }

    Item* Alloc() override {
        if (Capacity == m_allocated) {
            return nullptr;
        }

        uint16_t block_ptr = m_next_block[m_alloc_ptr];
        Advance(m_alloc_ptr);
        m_allocated++;

        return &m_blocks[block_ptr];
    }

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
    uint16_t m_allocated = 0;
    uint16_t m_alloc_ptr = 0;
    uint16_t m_free_ptr = 0;
    uint16_t m_next_block[Capacity]{0};
    Item m_blocks[Capacity]{};

    inline static void Advance(uint16_t& ptr) {
        if (Capacity > ++ptr) {
            return;
        }

        ptr = 0;
    }
};