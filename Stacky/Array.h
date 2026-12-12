#ifndef ARRAY_H
#define ARRAY_H

/**
 * @file Array.h
 * @brief Fixed-capacity statically allocated array container.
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

#include "Platform.h"

class Array_Fixtures;

namespace Stacky {
    /**
     * @class IArrayView
     * @brief  Fixed-capacity static array container.
     *
     * @tparam Item Type of elements stored in the container.
     */
    template <class Item>
    struct IArray {
#ifndef STACKY_NO_VIRTUAL_DTOR
        virtual ~IArray() = default;
#endif
        // Element access

        /**
         * @brief Accesses the element at the specified index without bounds checking.
         * @param index Position of the element to return.
         * @return Reference to the requested element.
         */
        virtual Item& operator[](uint16_t index) = 0;

        /**
         * @brief Accesses the element at the specified index without bounds checking (const).
         * @param index Position of the element to return.
         * @return Const reference to the requested element.
         */
        virtual const Item& operator[](uint16_t index) const = 0;

        /**
         * @brief Accesses the element at the specified index.
         * @warning Does not perform bounds checking; ensure Has(index) is true before calling.
         * @param index Position of the element to return.
         * @return Reference to the requested element.
         */
        virtual Item& At(uint16_t index) = 0;

        /**
         * @brief Accesses the element at the specified index (const).
         * @warning Does not perform bounds checking; ensure Has(index) is true before calling.
         * @param index Position of the element to return.
         * @return Const reference to the requested element.
         */
        virtual const Item& At(uint16_t index) const = 0;

        /**
         * @brief Returns a reference to the last element in the array.
         * @warning Calling this on an empty array causes undefined behavior.
         * @return Reference to the last element.
         */
        virtual Item& Back() = 0;

        /**
         * @brief Returns a const reference to the last element in the array.
         * @warning Calling this on an empty array causes undefined behavior.
         * @return Const reference to the last element.
         */
        virtual const Item& Back() const = 0;

        // Capacity

        /**
         * @brief Returns the current number of elements in the array.
         * @return Number of stored elements.
         */
        virtual uint16_t Size() const = 0;

        /**
         * @brief Returns the remaining free space in the array.
         * @return Number of elements that can still be added (Capacity - Size()).
         */
        virtual uint16_t Available() const = 0;

        /**
         * @brief Checks whether the given index is within the valid range of stored elements.
         * @param index Index to check.
         * @return true if index < Size(), false otherwise.
         */
        virtual bool Has(uint16_t index) const = 0;

        // Modifiers

        /**
         * @brief Appends a copy of the given element to the end of the array.
         * @note If the array is already full (Size() == Capacity), the call is safely ignored.
         * @param item The element value to append.
         */
        virtual void PushBack(const Item& item) = 0;

        /**
         * @brief Removes the last element of the array.
         * @note If the array is empty, the call is safely ignored.
         */
        virtual void PopBack() = 0;

        /**
         * @brief Removes all elements from the array by resetting its size to zero.
         */
        virtual void Clear() = 0;

        /**
         * @brief Returns a pointer to the underlying array storage.
         * @return Pointer to the first element of the array.
         * @note The returned pointer provides direct access to the entire storage buffer,
         *       including elements beyond the current Size().
         */
        virtual const Item* Data() const = 0;
    };

    /**
     * @brief Fixed-capacity static array container without dynamic memory allocation.
     *
     * @tparam Item Type of elements stored in the array.
     * @tparam Capacity Maximum number of elements the array can hold.
     */
    template <class Item, uint16_t Capacity>
    class Array : public IArray<Item> {
        friend class ::Array_Fixtures;
    public:
        ~Array() {
            Clear();
        };

        // Element access

        /**
         * @brief Accesses the element at the specified index without bounds checking.
         * @param index Position of the element to return.
         * @return Reference to the requested element.
         */
        Item& operator[](uint16_t index) override { return m_items[index]; }

        /**
         * @brief Accesses the element at the specified index without bounds checking (const).
         * @param index Position of the element to return.
         * @return Const reference to the requested element.
         */
        const Item& operator[](uint16_t index) const override { return m_items[index]; }

        /**
         * @brief Accesses the element at the specified index.
         * @warning Does not perform bounds checking; ensure Has(index) is true before calling.
         * @param index Position of the element to return.
         * @return Reference to the requested element.
         */
        Item& At(uint16_t index) override { return m_items[index]; }

        /**
         * @brief Accesses the element at the specified index (const).
         * @warning Does not perform bounds checking; ensure Has(index) is true before calling.
         * @param index Position of the element to return.
         * @return Const reference to the requested element.
         */
        const Item& At(uint16_t index) const override { return m_items[index]; }

        /**
         * @brief Returns a reference to the last element in the array.
         * @warning Calling this on an empty array causes undefined behavior.
         * @return Reference to the last element.
         */
        Item& Back() override { return m_items[m_size - 1]; }

        /**
         * @brief Returns a const reference to the last element in the array.
         * @warning Calling this on an empty array causes undefined behavior.
         * @return Const reference to the last element.
         */
        const Item& Back() const override { return m_items[m_size - 1]; }

        // Capacity

        /**
         * @brief Returns the current number of elements in the array.
         * @return Number of stored elements.
         */
        uint16_t Size() const override { return m_size; }

        /**
         * @brief Returns the remaining free space in the array.
         * @return Number of elements that can still be added (Capacity - Size()).
         */
        uint16_t Available() const override { return Capacity - m_size; }

        /**
         * @brief Checks whether the given index is within the valid range of stored elements.
         * @param index Index to check.
         * @return true if index < Size(), false otherwise.
         */
        bool Has(uint16_t index) const override { return index < m_size; }

        // Modifiers

        /**
         * @brief Appends a copy of the given element to the end of the array.
         * @note If the array is already full (Size() == Capacity), the call is safely ignored.
         * @param item The element value to append.
         */
        void PushBack(const Item& item) override {
            if (m_size < Capacity) {
                m_items[m_size++] = item;
            }
        }

        /**
         * @brief Removes the last element of the array.
         * @note If the array is empty, the call is safely ignored.
         */
        void PopBack() override {
            if (m_size > 0) {
                --m_size;
            }
        }

        /**
         * @brief Removes all elements from the array by resetting its size to zero.
         */
        void Clear() override {
            m_size = 0;
        }

        /**
         * @brief Returns a pointer to the underlying array storage.
         * @return Pointer to the first element of the array.
         * @note The returned pointer provides direct access to the entire storage buffer,
         *       including elements beyond the current Size().
         */
        const Item* Data() const override {
            return m_items;
        }

    private:
        Item m_items[Capacity]{}; ///< Underlying static storage buffer.
        uint16_t m_size = 0;      ///< Current number of elements in the array.
    };
}

#endif // ARRAY_H
