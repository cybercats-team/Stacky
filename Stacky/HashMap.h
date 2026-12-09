#ifndef HASHMAP_H
#define HASHMAP_H

#include "Array.h"
#include "LinkedList.h"

namespace Stacky {
    template <class Key, class Value, uint16_t Capacity> class HashMap;

    template <class Key, class Value> struct HashMapTraits {                
        struct BucketItem {
            Key key;
            Value value;
        };

        class BucketList : public BasicLinkedList<BucketItem> {
            template<uint16_t Capacity> friend class HashMap<Key, Value, Capacity>;
        public:
            using Iterator = typename BasicLinkedList<BucketItem>::Iterator;
            using ListItem = typename BasicLinkedList<BucketItem>::ListItem;

        protected:
            BucketItem* Alloc() override { 
                return nullptr == m_alloc 
                    ? nullptr : m_alloc->Alloc(); 
            };

            void Free(BucketItem* item_ptr) override {
                if (nullptr != m_alloc) {
                    m_alloc->Free(item_ptr);
                }
            };

        private:
            IStackAlloc<BucketItem>* m_alloc = nullptr;
        };

        class Iterator {
            template<uint16_t Capacity> friend class HashMap<Key, Value, Capacity>;
        public:
            operator bool() {
                return nullptr != m_item && nullptr != m_buckets;
            }

            const Key& GetKey() {
                return m_bucket_item->Key;
            }

            Value& GetValue() {
                return m_bucket_item->Value;
            }
        private:
            IArray<BucketList>* m_buckets = nullptr;
            uint16_t m_bucket_index = 0;
            BucketList::Iterator m_bucket_item{};
        };

    };

    template <class Key, class Value> struct IHashMap {
        using BucketItem = typename HashMapTraits<Key, Value>::BucketItem;
        using BucketList = typename HashMapTraits<Key, Value>::BucketList;
        using Iterator = typename HashMapTraits<Key, Value>::Iterator;

        ~IHashMap() = default;



    };

    template <class Key, class Value, uint16_t Capacity> class HashMap : public IHashMap<Key, Value> {

    };
}

#endif