#ifndef ARRAYVIEW_H
#define ARRAYVIEW_H

/**
 * @file ArrayView.h
 * @brief Fixed-capacity circular array container.
 *
 * Provides a statically allocated circular array with STL-like
 * element access and front/back insertion and removal operations.
 *
 * The container does not use dynamic memory allocation.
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

class ArrayView_Fixtures;

namespace Stacky {
    /**
     * @class IArrayView
     * @brief Interface for fixed-capacity circular array container.
     *
     * @tparam Item Type of elements stored in the container.
     */
    template <class Item>
    struct IArrayView {    
#ifndef STACKY_NO_VIRTUAL_DTOR
        virtual ~IArrayView() = default;
#endif

        /** @name Capacity and Size
         *  @{
         */

         /**
          * @brief Returns the current number of elements.
          *
          * @return Number of stored elements.
          */
        virtual uint16_t Size() const = 0;

        /**
         * @brief Returns the number of available element slots.
         *
         * @return Remaining capacity.
         */
        virtual uint16_t Available() const = 0;

        /**
         * @brief Checks whether a logical index references an existing element.
         *
         * @param index Logical element index.
         *
         * @return true if index is within the current container size;
         *         false otherwise.
         */
        virtual bool Has(uint16_t index) const = 0;

        /** @} */

        /** @name Element Modifiers
         *  @{
         */

         /**
          * @brief Inserts an element at the front of the container.
          *
          * @param item Element to insert.
          */
        virtual void PushFront(const Item& item) = 0;

        /**
         * @brief Removes the first element.
         *
         * @pre Container must not be empty.
         */
        virtual void PopFront() = 0;

        /**
         * @brief Inserts an element at the back of the container.
         *
         * @param item Element to insert.
         */
        virtual void PushBack(const Item& item) = 0;

        /**
         * @brief Removes the last element.
         *
         * @pre Container must not be empty.
         */
        virtual void PopBack() = 0;

        /**
         * @brief Removes all elements from the container.
         */
        virtual void Clear() = 0;

        /** @} */

        /** @name Element Access
         *  @{
         */

         /**
          * @brief Accesses an element by its logical index.
          *
          * @param index Logical element index.
          *
          * @return Reference to the requested element.
          *
          * @pre index < Size().
          */
        virtual Item& operator[](uint16_t index) = 0;

        /**
         * @brief Accesses an element by its logical index (const version).
         *
         * @param index Logical element index.
         *
         * @return Const reference to the requested element.
         *
         * @pre index < Size().
         */
        virtual const Item& operator[](uint16_t index) const = 0;

        /**
         * @brief Accesses an element by its logical index.
         *
         * @param index Logical element index.
         *
         * @return Reference to the requested element.
         *
         * @pre index < Size().
         */
        virtual Item& At(uint16_t index) = 0;

        /**
         * @brief Accesses an element by its logical index (const version).
         *
         * @param index Logical element index.
         *
         * @return Const reference to the requested element.
         *
         * @pre index < Size().
         */
        virtual const Item& At(uint16_t index) const = 0;

        /**
         * @brief Returns a reference to the last element.
         *
         * @return Reference to the last element.
         *
         * @pre Container must not be empty.
         */
        virtual Item& Back() = 0;

        /**
         * @brief Returns a const reference to the last element.
         *
         * @return Const reference to the last element.
         *
         * @pre Container must not be empty.
         */
        virtual const Item& Back() const = 0;

        /**
         * @brief Returns a reference to the first element.
         *
         * @return Reference to the first element.
         *
         * @pre Container must not be empty.
         */
        virtual Item& Front() = 0;

        /**
         * @brief Returns a const reference to the first element.
         *
         * @return Const reference to the first element.
         *
         * @pre Container must not be empty.
         */
        virtual const Item& Front() const = 0;

        /** @} */
    };

     /**
      * @class ArrayView
      * @brief Fixed-capacity circular array container.
      *
      * ArrayView provides a circular storage layout that allows efficient
      * insertion and removal of elements at both ends without shifting
      * existing elements.
      *
      * The logical element order is independent of its physical position
      * in the underlying storage.
      *
      * @tparam Item      Type of elements stored in the container.
      * @tparam Capacity  Maximum number of elements.
      *
      * @pre Capacity > 0.
      */
    template <class Item, uint16_t Capacity>
    class ArrayView : public IArrayView<Item> {
        friend class ::ArrayView_Fixtures;
    public:

        /** @name Capacity and Size
         *  @{
         */

         /**
          * @brief Returns the current number of elements.
          *
          * @return Number of stored elements.
          */
        uint16_t Size() const override {
            return m_size;
        }

        /**
         * @brief Returns the number of available element slots.
         *
         * @return Remaining capacity.
         */
        uint16_t Available() const override {
            return Capacity - m_size;
        }

        /**
         * @brief Checks whether a logical index references an existing element.
         *
         * @param index Logical element index.
         *
         * @return true if index is within the current container size;
         *         false otherwise.
         */
        bool Has(uint16_t index) const override {
            return index < m_size;
        }

        /** @} */

        /** @name Element Modifiers
         *  @{
         */

         /**
          * @brief Inserts an element at the front of the container.
          *
          * Moves the starting position backwards with circular wrap-around.
          *
          * If the container is full, the operation has no effect.
          *
          * @param item Element to insert.
          */
        void PushFront(const Item& item) override {
            if (m_size >= Capacity) {
                return;
            }

            m_start = (m_start == 0U) ? Capacity - 1U : m_start - 1U;
            m_size++;

            m_items[m_start] = item;
        }

        /**
         * @brief Removes the first element.
         *
         * Moves the starting position forwards with circular wrap-around.
         *
         * @pre Container must not be empty.
         */
        void PopFront() override {
            m_start = (m_start == Capacity - 1U) ? 0U : m_start + 1U;
            --m_size;
        }

        /**
         * @brief Inserts an element at the back of the container.
         *
         * If the container is full, the operation has no effect.
         *
         * @param item Element to insert.
         */
        void PushBack(const Item& item) override {
            if (m_size >= Capacity) {
                return;
            }

            m_items[GetIndex(m_size++)] = item;
        }

        /**
         * @brief Removes the last element.
         *
         * @pre Container must not be empty.
         */
        void PopBack() override {
            --m_size;
        }

        /**
         * @brief Removes all elements from the container.
         *
         * Resets the logical size and starting position.
         * The underlying storage is not cleared.
         */
        void Clear() override {
            m_size = 0;
            m_start = 0;
        }

        /** @} */

        /** @name Element Access
         *  @{
         */

         /**
          * @brief Accesses an element by its logical index.
          *
          * Provides unchecked access to an element.
          *
          * @param index Logical element index.
          *
          * @return Reference to the requested element.
          *
          * @pre index < Size().
          */
        Item& operator[](uint16_t index) override {
            return m_items[GetIndex(index)];
        }

        /**
         * @brief Accesses an element by its logical index (const version).
         *
         * Provides unchecked access to an element.
         *
         * @param index Logical element index.
         *
         * @return Const reference to the requested element.
         *
         * @pre index < Size().
         */
        const Item& operator[](uint16_t index) const override {
            return m_items[GetIndex(index)];
        }

        /**
         * @brief Accesses an element by its logical index.
         *
         * Provides unchecked access to an element.
         *
         * @param index Logical element index.
         *
         * @return Reference to the requested element.
         *
         * @pre index < Size().
         */
        Item& At(uint16_t index) override {
            return m_items[GetIndex(index)];
        }

        /**
         * @brief Accesses an element by its logical index (const version).
         *
         * Provides unchecked access to an element.
         *
         * @param index Logical element index.
         *
         * @return Const reference to the requested element.
         *
         * @pre index < Size().
         */
        const Item& At(uint16_t index) const override {
            return m_items[GetIndex(index)];
        }

        /**
         * @brief Returns a reference to the last element.
         *
         * @return Reference to the last element.
         *
         * @pre Container must not be empty.
         */
        Item& Back() override {
            return m_items[GetIndex(m_size - 1U)];
        }

        /**
         * @brief Returns a const reference to the last element.
         *
         * @return Const reference to the last element.
         *
         * @pre Container must not be empty.
         */
        const Item& Back() const override {
            return m_items[GetIndex(m_size - 1U)];
        }

        /**
         * @brief Returns a reference to the first element.
         *
         * @return Reference to the first element.
         *
         * @pre Container must not be empty.
         */
        Item& Front() override {
            return m_items[GetIndex(0)];
        }

        /**
         * @brief Returns a const reference to the first element.
         *
         * @return Const reference to the first element.
         *
         * @pre Container must not be empty.
         */
        const Item& Front() const override {
            return m_items[GetIndex(0)];
        }

        /** @} */

    protected:

        /** @name Internal Indexing
         *  @{
         */

         /**
          * @brief Converts a logical index into a physical storage index.
          *
          * Calculates the corresponding array position while accounting
          * for circular wrap-around.
          *
          * Uses conditional subtraction instead of modulo arithmetic.
          *
          * @param index Logical index.
          *
          * @return Corresponding physical storage index.
          *
          * @pre index < Capacity.
          */
        inline uint16_t GetIndex(uint16_t index) const {
            const uint16_t remaining = Capacity - m_start;

            return (index >= remaining)
                ? index - remaining
                : m_start + index;
        }

        /** @} */

    private:

        /** @brief Statically allocated element storage. */
        Item m_items[Capacity]{};

        /** @brief Current number of stored elements. */
        uint16_t m_size = 0;

        /** @brief Physical index of the first logical element. */
        uint16_t m_start = 0;
    };
}

#endif