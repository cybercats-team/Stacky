#ifndef LINKEDLIST_H
#define LINKEDLIST_H

/**
 * @file LinkedList.h
 * @brief Statically allocated doubly linked list implementation.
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

#include "StackAlloc.h"

class LinkedList_Fixtures;

namespace Stacky {
    template <class Item> class BasicLinkedList;

    /**
     * @brief Provides type definitions associated with a linked list.
     *
     * Defines the node type used to store list elements and the iterator
     * type used to traverse the list.
     *
     * @tparam Item Type of elements stored in the list.
     */
    template <class Item>
    struct LinkedListTraits {
        /**
         * @brief Represents a node in the linked list.
         *
         * Each node stores an element and pointers to its neighboring nodes.
         *
         * @note This type is used by the stack allocator to define the
         *       storage required for list elements.
         */
        struct ListItem {
            Item value{};       ///< Value stored in the node.
            ListItem* prev = nullptr; ///< Pointer to the previous node.
            ListItem* next = nullptr; ///< Pointer to the next node.
        };

        /**
         * @brief Iterator for traversing the linked list.
         *
         * An Iterator stores a pointer to a list node and provides access
         * to its value and neighboring elements.
         *
         * An invalid iterator is represented by a null node pointer.
         *
         * @note An iterator becomes invalid when the node it references
         *       is deleted or when the list is cleared.
         */
        class Iterator {
            friend class BasicLinkedList<Item>;
            friend class ::LinkedList_Fixtures;

        public:
            Iterator() = default;

            /**
             * @brief Checks whether the iterator references a valid node.
             *
             * @return true if the iterator references a node;
             *         false otherwise.
             */
            operator bool() const {
                return nullptr != m_item;
            }

            /**
             * @brief Accesses the value referenced by the iterator.
             *
             * @return Reference to the element stored in the current node.
             *
             * @pre The iterator must be valid.
             */
            Item& operator*() {
                return m_item->value;
            }

            /**
             * @brief Creates an iterator pointing to the next node.
             *
             * @return Iterator pointing to the next node, or an invalid
             *         iterator if the current iterator is invalid or
             *         references the last node.
             */
            Iterator Next() {
                return Iterator(*this ? m_item->next : nullptr);
            }

            /**
             * @brief Creates an iterator pointing to the previous node.
             *
             * @return Iterator pointing to the previous node, or an invalid
             *         iterator if the current iterator is invalid or
             *         references the first node.
             */
            Iterator Prev() {
                return Iterator(*this ? m_item->prev : nullptr);
            }

        private:

            /**
             * @brief Constructs an iterator for the specified node.
             *
             * @param item Pointer to the node to reference.
             *             Defaults to nullptr.
             */
            explicit Iterator(ListItem* item)
                : m_item(item) {}

            ListItem* m_item = nullptr; ///< Pointer to the referenced node.
        };
    };

    /**
     * @brief Interface for a doubly linked list.
     *
     * Defines the common operations supported by linked list
     * implementations, including element access, insertion, deletion,
     * and list clearing.
     *
     * @tparam Item Type of elements stored in the list.
     */
    template <class Item>
    struct ILinkedList {
    public:
        /**
         * @brief Iterator type used to traverse the linked list.
         */
        using Iterator = typename LinkedListTraits<Item>::Iterator;

        /**
         * @brief Node type used to store linked-list elements.
         */
        using ListItem = typename LinkedListTraits<Item>::ListItem;

        /**
         * @brief Destroys the linked list interface.
         *
         * Provides a virtual destructor to ensure proper destruction
         * of derived linked list implementations through an interface pointer.
         */
#ifndef STACKY_NO_VIRTUAL_DTOR
        virtual ~ILinkedList() = default;
#endif

        /**
         * @brief Gets the number of elements currently stored in the list.
         *
         * @return Current number of elements.
         */
        virtual uint16_t Size() = 0;

        /**
         * @brief Gets an iterator to the first element.
         *
         * @return Iterator pointing to the first element, or an invalid
         *         iterator if the list is empty.
         */
        virtual Iterator Head() = 0;

        /**
         * @brief Gets an iterator to the last element.
         *
         * @return Iterator pointing to the last element, or an invalid
         *         iterator if the list is empty.
         */
        virtual Iterator Tail() = 0;

        /**
         * @brief Removes all elements from the list.
         *
         * Releases all allocated nodes back to the allocator and resets
         * the list to its initial empty state.
         *
         * @note All iterators referencing elements in the list become invalid.
         *
         * @complexity O(n), where n is the number of elements in the list.
         */
        virtual void Clear() = 0;

        /**
         * @brief Inserts an element at the beginning of the list.
         *
         * @param value Element value to insert.
         *
         * @return Iterator pointing to the newly inserted element.
         *         Returns an invalid iterator if allocation fails.
         *
         * @complexity O(1).
         */
        virtual Iterator Prepend(const Item& value) = 0;

        /**
         * @brief Inserts an element at the end of the list.
         *
         * @param value Element value to insert.
         *
         * @return Iterator pointing to the newly inserted element.
         *         Returns an invalid iterator if allocation fails.
         *
         * @complexity O(1).
         */
        virtual Iterator Append(const Item& value) = 0;

        /**
         * @brief Inserts an element immediately after the specified element.
         *
         * @param at Iterator referencing the element after which the new
         *           element will be inserted.
         * @param value Element value to insert.
         *
         * @return Iterator pointing to the newly inserted element.
         *         Returns an invalid iterator if allocation fails.
         *
         * @pre The iterator must be valid and reference an element
         *      belonging to this list.
         *
         * @note If the specified element is the last element, Append()
         *       is used.
         *
         * @complexity O(1).
         */
        virtual Iterator InsertAfter(const Iterator& at, const Item& value) = 0;

        /**
         * @brief Inserts an element immediately before the specified element.
         *
         * @param at Iterator referencing the element before which the new
         *           element will be inserted.
         * @param value Element value to insert.
         *
         * @return Iterator pointing to the newly inserted element.
         *         Returns an invalid iterator if allocation fails.
         *
         * @pre The iterator must be valid and reference an element
         *      belonging to this list.
         *
         * @note If the specified element is the first element, Prepend()
         *       is used.
         *
         * @complexity O(1).
         */
        virtual Iterator InsertBefore(const Iterator& at, const Item& value) = 0;

        /**
         * @brief Removes the first element from the list.
         *
         * Releases the first node back to the allocator and updates
         * the list's head pointer.
         *
         * @return Iterator pointing to the new first element, or an invalid
         *         iterator if the list becomes empty.
         *
         * @pre The list must not be empty.
         *
         * @complexity O(1).
         */
        virtual Iterator DeleteHead() = 0;

        /**
         * @brief Removes the last element from the list.
         *
         * Releases the last node back to the allocator and updates
         * the list's tail pointer.
         *
         * @return Iterator pointing to the new last element, or an invalid
         *         iterator if the list becomes empty.
         *
         * @pre The list must not be empty.
         *
         * @complexity O(1).
         */
        virtual Iterator DeleteTail() = 0;

        /**
         * @brief Removes the element referenced by an iterator and returns
         *        an iterator to the next element.
         *
         * @param at Iterator referencing the element to remove.
         *
         * @return Iterator pointing to the element that followed the removed
         *         element, or an invalid iterator if no next element exists.
         *
         * @pre The iterator must be valid and reference an element
         *      belonging to this list.
         *
         * @note If the first element is removed, DeleteHead() is used.
         *       If the last element is removed, the returned iterator is invalid.
         *
         * @complexity O(1).
         */
        virtual Iterator DeleteAndNext(const Iterator& at) = 0;

        /**
         * @brief Removes the element referenced by an iterator and returns
         *        an iterator to the previous element.
         *
         * @param at Iterator referencing the element to remove.
         *
         * @return Iterator pointing to the element that preceded the removed
         *         element, or an invalid iterator if no previous element exists.
         *
         * @pre The iterator must be valid and reference an element
         *      belonging to this list.
         *
         * @note If the last element is removed, DeleteTail() is used.
         *       If the first element is removed, the returned iterator is invalid.
         *
         * @complexity O(1).
         */
        virtual Iterator DeleteAndPrev(const Iterator& at) = 0;
    };

    /**
     * @brief A statically allocated doubly linked list.
     *
     * LinkedList provides a doubly linked list implementation that uses
     * an external stack allocator to manage its nodes.
     *
     * Unlike dynamically allocated standard containers, LinkedList does
     * not allocate memory from the heap. Its maximum capacity is determined
     * by the capacity of the supplied allocator.
     *
     * The allocator must remain valid for the entire lifetime of the list.
     *
     * @tparam Item Type of elements stored in the list.
     *
     * @note Insertion operations return an invalid Iterator if the allocator
     *       cannot provide another node.
     */
    template <class Item>
    class BasicLinkedList : public ILinkedList<Item> {
        friend class ::LinkedList_Fixtures;

    public:
        using Iterator = typename ILinkedList<Item>::Iterator;
        using ListItem = typename ILinkedList<Item>::ListItem;

        /**
         * @brief Gets the number of elements currently stored in the list.
         *
         * @return Current number of elements.
         */
        uint16_t Size() override {
            return m_size;
        }

        /**
         * @brief Gets an iterator to the first element.
         *
         * @return Iterator pointing to the first element, or an invalid
         *         iterator if the list is empty.
         */
        Iterator Head() override {
            return Iterator(m_head);
        }

        /**
         * @brief Gets an iterator to the last element.
         *
         * @return Iterator pointing to the last element, or an invalid
         *         iterator if the list is empty.
         */
        Iterator Tail() override {
            return Iterator(m_tail);
        }

        /**
         * @brief Removes all elements from the list.
         *
         * Releases all allocated nodes back to the allocator and resets
         * the list to its initial empty state.
         *
         * @note All iterators referencing elements in the list become invalid.
         *
         * @complexity O(n), where n is the number of elements in the list.
         */
        void Clear() override {
            auto* item = m_head;
            ListItem* next = nullptr;

            while (nullptr != item) {
                next = item->next;

                Free(item);
                item = next;
            }

            m_size = 0;
            m_head = nullptr;
            m_tail = nullptr;
        }

        /**
         * @brief Inserts an element at the beginning of the list.
         *
         * @param value Element value to insert.
         *
         * @return Iterator pointing to the newly inserted element.
         *         Returns an invalid iterator if allocation fails.
         *
         * @complexity O(1).
         */
        Iterator Prepend(const Item& value) override {
            auto it = Create(value);

            if (!it || Initialize(it)) {
                return it;
            }

            auto* item = it.m_item;

            item->next = m_head;
            m_head->prev = item;
            m_head = item;

            return it;
        }

        /**
         * @brief Inserts an element at the end of the list.
         *
         * @param value Element value to insert.
         *
         * @return Iterator pointing to the newly inserted element.
         *         Returns an invalid iterator if allocation fails.
         *
         * @complexity O(1).
         */
        Iterator Append(const Item& value) override {
            auto it = Create(value);

            if (!it || Initialize(it)) {
                return it;
            }

            auto* item = it.m_item;

            item->prev = m_tail;
            m_tail->next = item;
            m_tail = item;

            return it;
        }

        /**
         * @brief Inserts an element immediately after the specified element.
         *
         * @param at Iterator referencing the element after which the new
         *           element will be inserted.
         * @param value Element value to insert.
         *
         * @return Iterator pointing to the newly inserted element.
         *         Returns an invalid iterator if allocation fails.
         *
         * @pre The iterator must be valid and reference an element
         *      belonging to this list.
         *
         * @note If the specified element is the last element, Append()
         *       is used.
         *
         * @complexity O(1).
         */
        Iterator InsertAfter(const Iterator& at, const Item& value) override {
            auto* after_item = at.m_item;

            if (m_tail == after_item) {
                return Append(value);
            }

            auto it = Create(value);

            if (!it) {
                return it;
            }

            auto* item = it.m_item;

            item->next = after_item->next;
            item->prev = after_item;

            after_item->next->prev = item;
            after_item->next = item;

            return it;
        }

        /**
         * @brief Inserts an element immediately before the specified element.
         *
         * @param at Iterator referencing the element before which the new
         *           element will be inserted.
         * @param value Element value to insert.
         *
         * @return Iterator pointing to the newly inserted element.
         *         Returns an invalid iterator if allocation fails.
         *
         * @pre The iterator must be valid and reference an element
         *      belonging to this list.
         *
         * @note If the specified element is the first element, Prepend()
         *       is used.
         *
         * @complexity O(1).
         */
        Iterator InsertBefore(const Iterator& at, const Item& value) override {
            auto* before_item = at.m_item;

            if (m_head == before_item) {
                return Prepend(value);
            }

            auto it = Create(value);

            if (!it) {
                return it;
            }

            auto* item = it.m_item;

            item->prev = before_item->prev;
            item->next = before_item;

            before_item->prev->next = item;
            before_item->prev = item;

            return it;
        }

        /**
         * @brief Removes the first element from the list.
         *
         * Releases the first node back to the allocator and updates
         * the list's head pointer.
         *
         * @return Iterator pointing to the new first element, or an invalid
         *         iterator if the list becomes empty.
         *
         * @pre The list must not be empty.
         *
         * @complexity O(1).
         */
        Iterator DeleteHead() override {
            auto* head_next = m_head->next;

            Free(m_head);
            m_size--;

            if (nullptr == (m_head = head_next)) {
                m_tail = nullptr;
            }
            else {
                m_head->prev = nullptr;
            }

            return Head();
        }

        /**
         * @brief Removes the last element from the list.
         *
         * Releases the last node back to the allocator and updates
         * the list's tail pointer.
         *
         * @return Iterator pointing to the new last element, or an invalid
         *         iterator if the list becomes empty.
         *
         * @pre The list must not be empty.
         *
         * @complexity O(1).
         */
        Iterator DeleteTail() override {
            auto* tail_prev = m_tail->prev;

            Free(m_tail);
            m_size--;

            if (nullptr == (m_tail = tail_prev)) {
                m_head = nullptr;
            }
            else {
                m_tail->next = nullptr;
            }

            return Tail();
        }

        /**
         * @brief Removes the element referenced by an iterator and returns
         *        an iterator to the next element.
         *
         * @param at Iterator referencing the element to remove.
         *
         * @return Iterator pointing to the element that followed the removed
         *         element, or an invalid iterator if no next element exists.
         *
         * @pre The iterator must be valid and reference an element
         *      belonging to this list.
         *
         * @note If the first element is removed, DeleteHead() is used.
         *       If the last element is removed, the returned iterator is invalid.
         *
         * @complexity O(1).
         */
        Iterator DeleteAndNext(const Iterator& at) override {
            if (m_head == at.m_item) {
                return DeleteHead();
            }

            if (m_tail == at.m_item) {
                return DeleteTail().Next();
            }

            auto* item_next = at.m_item->next;

            Delete(at);
            return Iterator(item_next);
        }

        /**
         * @brief Removes the element referenced by an iterator and returns
         *        an iterator to the previous element.
         *
         * @param at Iterator referencing the element to remove.
         *
         * @return Iterator pointing to the element that preceded the removed
         *         element, or an invalid iterator if no previous element exists.
         *
         * @pre The iterator must be valid and reference an element
         *      belonging to this list.
         *
         * @note If the last element is removed, DeleteTail() is used.
         *       If the first element is removed, the returned iterator is invalid.
         *
         * @complexity O(1).
         */
        Iterator DeleteAndPrev(const Iterator& at) override {
            if (m_tail == at.m_item) {
                return DeleteTail();
            }

            if (m_head == at.m_item) {
                return DeleteHead().Prev();
            }

            auto* item_prev = at.m_item->prev;

            Delete(at);
            return Iterator(item_prev);
        }

    protected:
        /**
         * @brief Obtains storage for a new list node.
         *
         * Implementations provide the node storage used by insertion
         * operations.
         *
         * @return Pointer to an available node, or nullptr if no node can be
         *         allocated.
         */
        virtual ListItem* Alloc() = 0;

        /**
         * @brief Releases a list node back to its allocator.
         *
         * @pre The pointer must refer to a node previously returned by
         *      Alloc() and not yet released.
         */
        virtual void Free(ListItem*) = 0;

    private:

        ListItem* m_head = nullptr;     ///< Pointer to the first node.
        ListItem* m_tail = nullptr;     ///< Pointer to the last node.
        uint16_t m_size = 0;            ///< Number of elements in the list.

        /**
         * @brief Allocates and initializes a new list node.
         *
         * Requests a node from the allocator and assigns the specified value.
         * Increments the list size if allocation succeeds.
         *
         * @param value Value to store in the new node.
         *
         * @return Iterator pointing to the allocated node, or an invalid
         *         iterator if allocation fails.
         *
         * @note This method does not link the node into the list.
         */
        inline Iterator Create(const Item& value) {
            auto* item = Alloc();

            if (nullptr != item) {
                m_size++;
                item->value = value;
            }

            return Iterator(item);
        }

        /**
         * @brief Initializes the list with its first element.
         *
         * Sets both the head and tail pointers to the supplied node
         * when the list is empty.
         *
         * @param it Iterator referencing the node to initialize the list with.
         *
         * @return true if the list was empty and initialization succeeded;
         *         false if the list already contains elements.
         */
        inline bool Initialize(Iterator& it) {
            if (nullptr != m_tail) {
                return false;
            }

            m_head = it.m_item;
            m_tail = m_head;
            return true;
        }

        /**
         * @brief Removes a node from the list.
         *
         * Updates the neighboring nodes' links, releases the node back
         * to the allocator, and decrements the list size.
         *
         * @param it Iterator referencing the node to remove.
         *
         * @pre The iterator must be valid and reference a node belonging
         *      to this list.
         *
         * @note This method does not update the iterator itself.
         */
        inline void Delete(const Iterator& it) {
            auto* item = it.m_item;

            if (item->prev) {
                item->prev->next = item->next;
            }

            if (item->next) {
                item->next->prev = item->prev;
            }

            Free(item);
            m_size--;
        }
    };

    /**
     * @brief Doubly linked list backed by an external stack allocator.
     *
     * Provides the allocator implementation required by BasicLinkedList by
     * forwarding node allocation and release operations to an
     * IStackAlloc instance. The allocator is supplied by reference and is
     * not owned by the list.
     *
     * @tparam Item Type of elements stored in the list.
     *
     * @note The allocator must outlive the LinkedList instance.
     */
    template <class Item>
    class LinkedList : public BasicLinkedList<Item> {
    public:
        using Iterator = typename BasicLinkedList<Item>::Iterator;
        using ListItem = typename BasicLinkedList<Item>::ListItem;

        /**
         * @brief Constructs an empty linked list.
         *
         * @param alloc Reference to the allocator used for managing list nodes.
         *
         * @note The list does not take ownership of the allocator.
         *       The allocator must outlive the list.
         */
        explicit LinkedList(IStackAlloc<ListItem>& alloc)
            : m_alloc(alloc) {}

        /**
         * @brief Destroys the linked list.
         *
         * Releases all remaining nodes by calling Clear().
         *
         * @note The allocator must remain valid until the list is destroyed.
         */
        ~LinkedList() {
            this->Clear();
        }

    protected:
        /**
         * @brief Obtains a node from the supplied stack allocator.
         *
         * @return Pointer to an available node, or nullptr if the allocator
         *         has no available storage.
         */
        ListItem* Alloc() override {
            return m_alloc.Alloc();
        }

        /**
         * @brief Returns a node to the supplied stack allocator.
         *
         * @param item Pointer to the node to release.
         */
        void Free(ListItem* item) override {
            m_alloc.Free(item);
        }

    private:
        IStackAlloc<ListItem>& m_alloc; ///< Allocator used for node management.
    };
}

#endif // LINKEDLIST_H