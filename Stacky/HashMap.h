#ifndef HASHMAP_H
#define HASHMAP_H

/**
 * @file HashMap.h
 * @brief Statically bucketed hash map implementation.
 *
 * Stacky - A lightweight container library for embedded projects.
 *
 * Provides a fixed-capacity hash map using separate chaining for
 * collision resolution. Bucket elements are stored in linked lists
 * backed by an externally supplied stack allocator.
 *
 * The number of buckets is specified at compile time. The number
 * of stored elements is limited by the available allocator storage
 * and the representable size of the container.
 *
 * @note The implementation does not perform dynamic resizing or
 *       rehashing.
 */

#include "Hash.h"
#include "LinkedList.h"

class HashMap_Fixtures;

namespace Stacky {
    template <class Key, class Value, uint16_t Capacity>
    class HashMap;

    /**
     * @brief Provides type definitions associated with a hash map.
     *
     * Defines the element, bucket list, and iterator types used by
     * HashMap and its interface.
     *
     * @tparam Key Type of keys stored in the hash map.
     * @tparam Value Type of values associated with keys.
     */
    template <class Key, class Value>
    struct HashMapTraits {
        using KeyType = Key;       ///< Type of keys stored in the hash map.
        using ValueType = Value;   ///< Type of values associated with keys.

        /**
         * @brief Represents a key-value pair stored in a bucket.
         *
         * Each bucket item contains a key used for identification
         * and its associated value.
         */
        struct BucketItem {
            Key key;       ///< Key identifying the element.
            Value value;   ///< Value associated with the key.
        };

        /**
         * @brief Linked list used to store elements within a bucket.
         *
         * Extends BasicLinkedList to use an externally supplied
         * stack allocator for allocating and releasing list nodes.
         *
         * The allocator is configured by HashMap and is not owned
         * by the bucket list.
         *
         * @note The allocator must outlive the bucket list.
         */
        class BucketList : public BasicLinkedList<BucketItem> {
            template<class K, class V, uint16_t N> friend class HashMap;
            friend class ::HashMap_Fixtures;
        public:
            using Iterator = typename BasicLinkedList<BucketItem>::Iterator;   ///< Iterator for traversing bucket entries.
            using ListItem = typename BasicLinkedList<BucketItem>::ListItem;   ///< Linked list node type used to store bucket entries.

            /**
             * @brief Constructs an empty bucket list.
             *
             * The allocator is configured by the owning HashMap.
             */
            BucketList() = default;

            /**
             * @brief Destroys the bucket list.
             *
             * Releases all remaining nodes through the configured
             * allocator.
             */
            ~BucketList() override {
                this->Clear();
            }

            /**
             * @brief Copy construction is disabled.
             *
             * A bucket list references an external allocator and
             * manages allocated nodes. Copying is not supported.
             */
            BucketList(const BucketList&) = delete;

            /**
             * @brief Copy assignment is disabled.
             *
             * Copy assignment is not supported because the bucket
             * list manages nodes allocated through an external allocator.
             *
             * @return Reference to this bucket list.
             */
            BucketList& operator=(const BucketList&) = delete;

            /**
             * @brief Move construction is disabled.
             *
             * Bucket lists retain a pointer to an external allocator
             * and are not movable.
             */
            BucketList(BucketList&&) = delete;

            /**
             * @brief Move assignment is disabled.
             *
             * Move assignment is not supported because the bucket
             * list manages nodes allocated through an external allocator.
             *
             * @return Reference to this bucket list.
             */
            BucketList& operator=(BucketList&&) = delete;

        protected:

            /**
             * @brief Allocates storage for a new bucket list node.
             *
             * Forwards the allocation request to the configured
             * external allocator.
             *
             * @return Pointer to the allocated list node, or nullptr
             *         if no allocator is configured or allocation fails.
             */
            ListItem* Alloc() override {
                return nullptr == m_alloc
                    ? nullptr : m_alloc->Alloc();
            }

            /**
             * @brief Releases a bucket list node.
             *
             * Forwards the release request to the configured
             * external allocator.
             *
             * @param item_ptr Pointer to the node to release.
             */
            void Free(ListItem* item_ptr) override {
                if (nullptr != m_alloc) {
                    m_alloc->Free(item_ptr);
                }
            }

        private:
            IStackAlloc<ListItem>* m_alloc = nullptr; ///< Non-owning pointer to the node allocator.
        };

        /**
         * @brief Type of nodes used by bucket lists.
         *
         * Represents the linked list node containing a BucketItem.
         */
        using BucketListItem = typename BucketList::ListItem;

        /**
         * @brief Iterator for traversing hash map entries.
         *
         * Maintains the current bucket and linked-list iterator,
         * allowing traversal across bucket boundaries.
         *
         * Empty buckets are skipped automatically.
         *
         * An invalid iterator is represented by a null bucket pointer
         * or an invalid bucket list iterator.
         *
         * @note An iterator becomes invalid when its referenced entry
         *       is erased, the hash map is cleared, or the hash map
         *       is destroyed.
         */
        class Iterator {
            template<class K, class V, uint16_t N> friend class HashMap;
            friend class ::HashMap_Fixtures;
        public:

            /**
             * @brief Constructs an invalid iterator.
             */
            Iterator() = default;

            /**
             * @brief Checks whether the iterator references a valid entry.
             *
             * @return true if the iterator references a valid entry;
             *         false otherwise.
             */
            operator bool() const {
                return nullptr != m_buckets &&
                    static_cast<bool>(m_bucket_item);
            }

            /**
             * @brief Gets the key of the current entry.
             *
             * @return Constant reference to the current entry's key.
             *
             * @pre The iterator must be valid.
             */
            const Key& GetKey() {
                return (*m_bucket_item).key;
            }

            /**
             * @brief Gets the value of the current entry.
             *
             * @return Reference to the current entry's value.
             *
             * @pre The iterator must be valid.
             *
             * @note The returned reference allows modification of the
             *       stored value.
             */
            Value& GetValue() {
                return (*m_bucket_item).value;
            }

            /**
             * @brief Advances the iterator to the next hash map entry.
             *
             * First attempts to advance within the current bucket.
             * If the current bucket has no more entries, searches
             * subsequent buckets until a nonempty bucket is found.
             *
             * @return Iterator pointing to the next entry, or an invalid
             *         iterator if the current entry is invalid or no
             *         subsequent entry exists.
             *
             * @note Empty buckets are skipped automatically.
             *
             * @complexity O(1) when the next entry is in the current
             *             bucket; O(Capacity) in the worst case when
             *             searching subsequent buckets.
             */
            Iterator Next() {
                if (!*this) {
                    return {};
                }

                auto next = m_bucket_item.Next();

                if (next) {
                    return Iterator(
                        m_buckets,
                        m_buckets_count,
                        m_bucket_index,
                        next
                    );
                }

                auto next_bucket = NextBucket(
                    m_buckets, 
                    m_buckets_count,
                    static_cast<uint16_t>(m_bucket_index + 1)
                );

                return next_bucket < m_buckets_count
                    ? Iterator(m_buckets, m_buckets_count, next_bucket) 
                    : Iterator{};
            }

        private:

            /**
             * @brief Constructs an iterator for a specific bucket entry.
             *
             * @param buckets Pointer to the hash map bucket array.
             * @param buckets_count Number of buckets in the array.
             * @param index Index of the current bucket.
             * @param item Iterator referencing the current bucket entry.
             */
            explicit Iterator(
                BucketList* buckets,
                uint16_t buckets_count,
                uint16_t index,
                typename BucketList::Iterator item
            ) : m_buckets(buckets),
                m_buckets_count(buckets_count),
                m_bucket_index(index),
                m_bucket_item(item) {}

            /**
             * @brief Constructs an iterator pointing to the first entry of a bucket.
             *
             * Initializes the iterator using the head entry of the specified bucket.
             *
             * @param buckets Pointer to the hash map bucket array.
             * @param buckets_count Number of buckets in the array.
             * @param index Index of the bucket containing the entry.
             *
             * @pre buckets must not be nullptr.
             * @pre index must be less than buckets_count.
             * @pre The specified bucket must not be empty.
             */
            explicit Iterator(
                BucketList* buckets,
                uint16_t buckets_count,
                uint16_t index
            ) : Iterator(
                buckets, 
                buckets_count, 
                index, 
                buckets[index].Head()
            ) {}

            BucketList* m_buckets = nullptr;          ///< Pointer to the bucket array.
            uint16_t m_buckets_count = 0;             ///< Number of buckets.
            uint16_t m_bucket_index = 0;              ///< Index of the current bucket.
            typename BucketList::Iterator m_bucket_item{};    ///< Iterator to the current bucket entry.

            /**
             * @brief Finds the next nonempty bucket starting from the specified index.
             *
             * Searches the bucket array in ascending index order and returns
             * the index of the first bucket containing at least one entry.
             *
             * @param buckets Pointer to the hash map bucket array.
             * @param count Number of buckets in the array.
             * @param from Index from which the search begins, inclusive.
             *
             * @return Index of the first nonempty bucket, or count if no
             *         nonempty bucket exists in the searched range.
             *
             * @pre buckets must point to an array containing at least count buckets.
             * @pre from must not exceed count.
             *
             * @complexity O(count - from) in the worst case.
             */
            inline static uint16_t NextBucket(BucketList* buckets, uint16_t count, uint16_t from) {
                for (uint16_t index =
                    static_cast<uint16_t>(from);
                    index < count;
                    ++index
                ) {
                    auto head = buckets[index].Head();

                    if (head) {
                        return index;
                    }
                }

                return count;
            }
        };
    };

    /**
     * @brief Interface for a hash map.
     *
     * Defines the common operations supported by hash map
     * implementations, including lookup, insertion, access,
     * removal, traversal, and clearing.
     *
     * @tparam Key Type of keys stored in the hash map.
     * @tparam Value Type of values associated with keys.
     */
    template <class Key, class Value>
    struct IHashMap {
        using BucketItem = typename HashMapTraits<Key, Value>::BucketItem;           ///< Key-value pair stored in a bucket.
        using BucketList = typename HashMapTraits<Key, Value>::BucketList;           ///< Linked list used to store bucket entries.
        using BucketListItem = typename HashMapTraits<Key, Value>::BucketListItem;   ///< Node type used by bucket lists.
        using Iterator = typename HashMapTraits<Key, Value>::Iterator;               ///< Iterator for traversing hash map entries.
        using KeyType = typename HashMapTraits<Key, Value>::KeyType;                 ///< Key type stored in the hash map.
        using ValueType = typename HashMapTraits<Key, Value>::ValueType;             ///< Value type associated with keys.

        /**
         * @brief Destroys the hash map interface.
         *
         * Ensures proper destruction of derived implementations
         * through an interface pointer.
         */
#ifndef STACKY_NO_VIRTUAL_DTOR
        virtual ~IHashMap() = default;
#endif

        /**
         * @brief Searches for an entry with the specified key.
         *
         * @param key Key to search for.
         *
         * @return Iterator referencing the matching entry, or an
         *         invalid iterator if the key does not exist.
         */
        virtual Iterator Find(const Key& key) = 0;

        /**
         * @brief Inserts a new key-value pair.
         *
         * Inserts the specified pair if its key does not already
         * exist in the hash map.
         *
         * Existing entries with the same key are left unchanged.
         *
         * @param key Key identifying the new entry.
         * @param value Value associated with the key.
         *
         * @note If allocation fails, the entry is not inserted.
         *       If the key already exists, no changes are made.
         *
         * @note This operation does not provide an insertion status.
         */
        virtual void Emplace(const Key& key, const Value& value) = 0;

        /**
         * @brief Accesses the value associated with an existing key.
         *
         * Returns a mutable reference to the value associated with
         * the specified key.
         *
         * @param key Key identifying the existing entry.
         *
         * @return Reference to the associated value.
         *
         * @pre The specified key must exist in the hash map.
         *
         * @note This operation does not insert new entries.
         *       Accessing a nonexistent key results in undefined behavior.
         */
        virtual Value& operator[](const Key& key) = 0;

        /**
         * @brief Removes the entry associated with the specified key.
         *
         * If the key exists, its entry is removed and the associated
         * storage is returned to the allocator.
         *
         * @param key Key identifying the entry to remove.
         *
         * @note If the key does not exist, no changes are made.
         */
        virtual void Erase(const Key& key) = 0;

        /**
         * @brief Gets an iterator to the first hash map entry.
         *
         * Searches the bucket array in ascending index order and
         * returns the first available entry.
         *
         * @return Iterator referencing the first entry, or an invalid
         *         iterator if the hash map is empty.
         */
        virtual Iterator Entries() = 0;

        /**
         * @brief Gets the number of stored entries.
         *
         * @return Number of key-value pairs currently stored.
         */
        virtual uint16_t Size() = 0;

        /**
         * @brief Removes all entries from the hash map.
         *
         * Releases all allocated bucket nodes and resets the map
         * to its initial empty state.
         *
         * @note All iterators referencing entries become invalid.
         */
        virtual void Clear() = 0;
    };

    /**
     * @brief Fixed-bucket hash map implementation.
     *
     * Implements a hash map using a compile-time fixed number of
     * buckets and separate chaining for collision resolution.
     *
     * Each bucket contains a linked list of key-value pairs.
     * Entries are allocated and released through an external
     * stack allocator.
     *
     * The implementation does not perform dynamic resizing,
     * rehashing, or dynamic memory allocation.
     *
     * @tparam Key Type of keys stored in the hash map.
     * @tparam Value Type of values associated with keys.
     * @tparam Capacity Number of buckets allocated at compile time.
     *
     * @note Capacity represents the number of buckets, not the
     *       maximum number of entries.
     *
     * @note The total number of entries and the number of entries
     *       in an individual bucket must remain within the
     *       representable limits of uint16_t.
     *
     * @note The allocator supplied during construction is not owned
     *       by the hash map and must outlive it.
     */
    template <class Key, class Value, uint16_t Capacity>
    class HashMap : public IHashMap<Key, Value> {
        friend class ::HashMap_Fixtures;
    public:
        static_assert(Capacity > 0, "HashMap capacity must be greater than zero.");

        using BucketItem = typename HashMapTraits<Key, Value>::BucketItem;           ///< Key-value pair stored in a bucket.
        using BucketList = typename HashMapTraits<Key, Value>::BucketList;           ///< Linked list used to store bucket entries.
        using BucketListItem = typename HashMapTraits<Key, Value>::BucketListItem;   ///< Node type used by bucket lists.
        using Iterator = typename HashMapTraits<Key, Value>::Iterator;               ///< Iterator for traversing hash map entries.
        using KeyType = typename HashMapTraits<Key, Value>::KeyType;                 ///< Key type stored in the hash map.
        using ValueType = typename HashMapTraits<Key, Value>::ValueType;             ///< Value type associated with keys.

        /**
         * @brief Constructs an empty hash map.
         *
         * Associates every bucket with the supplied allocator.
         *
         * @param alloc External allocator used for allocating and
         *              releasing bucket list nodes.
         *
         * @note The allocator is not owned by the hash map and must
         *       outlive the hash map.
         *
         * @complexity O(Capacity).
         */
        explicit HashMap(IStackAlloc<BucketListItem>& alloc) {
            for (uint16_t index = 0; index < Capacity; ++index) {
                m_buckets[index].m_alloc = &alloc;
            }
        }

        /**
         * @brief Copy construction is disabled.
         *
         * Bucket lists reference an external allocator and manage
         * allocated nodes. Copying the hash map is not supported.
         */
        HashMap(const HashMap&) = delete;

        /**
         * @brief Copy assignment is disabled.
         *
         * Copy assignment is not supported because the hash map
         * manages bucket nodes allocated through an external allocator.
         *
         * @return Reference to this hash map.
         */
        HashMap& operator=(const HashMap&) = delete;

        /**
         * @brief Move construction is disabled.
         *
         * Bucket lists retain pointers to the externally supplied
         * allocator and are not movable.
         */
        HashMap(HashMap&&) = delete;

        /**
         * @brief Move assignment is disabled.
         *
         * Move assignment is not supported because the hash map
         * manages bucket nodes allocated through an external allocator.
         *
         * @return Reference to this hash map.
         */
        HashMap& operator=(HashMap&&) = delete;

        /**
         * @brief Searches for an entry with the specified key.
         *
         * Calculates the corresponding bucket index and searches
         * its linked list for a matching key.
         *
         * @param key Key to search for.
         *
         * @return Iterator referencing the matching entry, or an
         *         invalid iterator if the key does not exist.
         *
         * @complexity O(k), where k is the number of entries in
         *             the selected bucket.
         */
        Iterator Find(const Key& key) override {
            auto index = FindBucket(key);
            auto& bucket = m_buckets[index];
            auto it = FindBucketItem(bucket, key);

            return Iterator(m_buckets, Capacity, index, it);
        }

        /**
         * @brief Inserts a new key-value pair.
         *
         * Calculates the corresponding bucket index and checks
         * whether the key already exists.
         *
         * If the key is not present, a new entry is appended
         * to the corresponding bucket.
         *
         * @param key Key identifying the new entry.
         * @param value Value associated with the key.
         *
         * @note If the key already exists, its associated value
         *       remains unchanged.
         *
         * @note If allocation fails, the entry is not inserted
         *       and the map size remains unchanged.
         *
         * @note This operation does not provide an insertion status.
         *
         * @complexity O(k), where k is the number of entries in
         *             the selected bucket.
         */
        void Emplace(const Key& key, const Value& value) override {
            auto& bucket = m_buckets[FindBucket(key)];

            if (FindBucketItem(bucket, key)) {
                return;
            }

            auto inserted = bucket.Append(BucketItem{ key, value });

            if (inserted) {
                m_size++;
            }
        }

        /**
         * @brief Accesses the value associated with an existing key.
         *
         * Searches for the specified key and returns a mutable
         * reference to its associated value.
         *
         * @param key Key identifying the existing entry.
         *
         * @return Reference to the associated value.
         *
         * @pre The specified key must already exist in the hash map.
         *
         * @note This operation does not insert new entries.
         *       Accessing a nonexistent key results in undefined behavior.
         *
         * @complexity O(k), where k is the number of entries in
         *             the selected bucket.
         */
        Value& operator[](const Key& key) override {
            auto& bucket = m_buckets[FindBucket(key)];
            auto it = FindBucketItem(bucket, key);

            return (*it).value;
        }

        /**
         * @brief Removes the entry associated with the specified key.
         *
         * Searches for the specified key and removes the matching
         * entry if it exists.
         *
         * Releases the associated node through the configured
         * allocator and decrements the map size.
         *
         * @param key Key identifying the entry to remove.
         *
         * @note If the key does not exist, no changes are made.
         *
         * @note Iterators referencing the removed entry become invalid.
         *
         * @complexity O(k), where k is the number of entries in
         *             the selected bucket.
         */
        void Erase(const Key& key) override {
            auto& bucket = m_buckets[FindBucket(key)];
            auto it = FindBucketItem(bucket, key);

            if (it) {
                bucket.DeleteAndNext(it);
                m_size--;
            }
        }

        /**
         * @brief Gets an iterator to the first hash map entry.
         *
         * Searches the bucket array in ascending index order
         * and returns the first entry found.
         *
         * @return Iterator referencing the first entry, or an
         *         invalid iterator if the hash map is empty.
         *
         * @note Subsequent entries can be accessed using Iterator::Next().
         *
         * @complexity O(Capacity).
         */
        Iterator Entries() override {
            auto next_bucket = Iterator::NextBucket(m_buckets, Capacity, 0);

            return (next_bucket < Capacity) ? Iterator(m_buckets, Capacity, next_bucket) : Iterator{};
        }

        /**
         * @brief Gets the number of stored entries.
         *
         * @return Number of key-value pairs currently stored.
         *
         * @complexity O(1).
         */
        uint16_t Size() override {
            return m_size;
        }

        /**
         * @brief Removes all entries from the hash map.
         *
         * Clears every bucket and releases all allocated nodes
         * through the configured allocator.
         *
         * Resets the number of stored entries to zero.
         *
         * @note All iterators referencing existing entries become invalid.
         *
         * @complexity O(Capacity + n), where n is the number of
         *             stored entries.
         */
        void Clear() override {
            for (uint16_t index = 0; index < Capacity; ++index) {
                m_buckets[index].Clear();
            }

            m_size = 0;
        }

    protected:

        /**
         * @brief Calculates the bucket index for the specified key.
         *
         * Applies the configured Hash implementation and maps
         * the resulting hash value to the available bucket range.
         *
         * @param key Key used to calculate the bucket index.
         *
         * @return Bucket index in the range [0, Capacity).
         *
         * @note Keys considered equal must produce the same hash value
         *       to ensure correct lookup and collision handling.
         *
         * @complexity Depends on the Hash implementation.
         */
        inline uint16_t FindBucket(const Key& key) {
            return Hash<Key>{}(key) % Capacity;
        }

        /**
         * @brief Searches a bucket for an entry with the specified key.
         *
         * Iterates through the bucket linked list and compares
         * each stored key with the requested key.
         *
         * @param bucket Bucket to search.
         * @param key Key to locate.
         *
         * @return Iterator referencing the matching entry, or an
         *         invalid iterator if no matching entry exists.
         *
         * @note Key comparison uses operator!=.
         *
         * @complexity O(k), where k is the number of entries in the bucket.
         */
        typename BucketList::Iterator FindBucketItem(
            BucketList& bucket,
            const Key& key
        ) {
            auto it = bucket.Head();

            for (; it; it = it.Next()) {
                if (key != (*it).key) {
                    continue;
                }

                return it;
            }

            return it;
        }

    private:
        BucketList m_buckets[Capacity]{};  ///< Fixed array of hash map buckets.
        uint16_t m_size = 0;               ///< Number of stored key-value pairs.
    };
}

#endif