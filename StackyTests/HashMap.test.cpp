#include "pch.h"
#include "Stacky/HashMap.h"

class HashMap_Fixtures : public ::testing::Test {
protected:
    template <class Key, class Value, uint16_t Capacity>
    using HashMap = Stacky::HashMap<Key, Value, Capacity>;

    template <class Map>
    static uint16_t GetBucketSize(Map& map, uint16_t index) {
        return map.m_buckets[index].Size();
    }

    template <class Map>
    static uint16_t FindBucket(Map& map, const typename Map::KeyType& key) {
        return map.FindBucket(key);
    }

    template <class Map>
    static int FindKeyForBucket(
        Map& map,
        uint16_t bucket,
        int start = 0
    ) {

        for (int key = start; key < start + 100000; ++key) {
            if (map.FindBucket(key) == bucket) {
                return key;
            }
        }

        ADD_FAILURE() << "Could not find key for bucket " << bucket;
        return start;
    }
};

namespace HashMap_Tests {
    using namespace Stacky;

    using ::testing::Invoke;
    using ::testing::Return;
    using ::testing::StrictMock;

    template <class Item>
    class StackAllocMock : public IStackAlloc<Item> {
    public:
        MOCK_METHOD(uint16_t, Available, (), (override));
        MOCK_METHOD(Item*, Alloc, (), (override));
        MOCK_METHOD(void, Free, (Item* item_ptr), (override));
    };

    // ---------------------------------------------------------
    // Valid scenarios
    // ---------------------------------------------------------

    TEST_F(HashMap_Fixtures, ValidScenarios_Ctor_NewMapShouldBeEmpty) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Map map(alloc);

        EXPECT_EQ(map.Size(), 0);
        EXPECT_FALSE(map.Find(1));
        EXPECT_FALSE(map.Entries());
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Emplace_ShouldInsertNewEntry) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node));

        EXPECT_CALL(alloc, Free(&node));

        Map map(alloc);

        map.Emplace(10, 100);

        EXPECT_EQ(map.Size(), 1);

        auto it = map.Find(10);

        ASSERT_TRUE(it);
        EXPECT_EQ(it.GetKey(), 10);
        EXPECT_EQ(it.GetValue(), 100);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Emplace_ShouldInsertMultipleEntries) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[3]{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]))
            .WillOnce(Return(&nodes[2]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));
        EXPECT_CALL(alloc, Free(&nodes[2]));

        Map map(alloc);

        map.Emplace(1, 10);
        map.Emplace(2, 20);
        map.Emplace(3, 30);

        EXPECT_EQ(map.Size(), 3);

        EXPECT_EQ(map[1], 10);
        EXPECT_EQ(map[2], 20);
        EXPECT_EQ(map[3], 30);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Emplace_ShouldNotInsertDuplicateKey) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node));

        EXPECT_CALL(alloc, Free(&node));

        Map map(alloc);

        map.Emplace(10, 100);
        map.Emplace(10, 200);

        EXPECT_EQ(map.Size(), 1);
        EXPECT_EQ(map[10], 100);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Find_ShouldReturnMatchingEntry) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[2]{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));

        Map map(alloc);

        map.Emplace(10, 100);
        map.Emplace(20, 200);

        auto it = map.Find(20);

        ASSERT_TRUE(it);
        EXPECT_EQ(it.GetKey(), 20);
        EXPECT_EQ(it.GetValue(), 200);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Find_ShouldReturnInvalidIteratorForMissingKey) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Map map(alloc);

        EXPECT_FALSE(map.Find(10));
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Find_ShouldHandleCollisions) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[2]{};

        Map map(alloc);

        const auto first = 10;
        const auto bucket = FindBucket(map, first);
        const auto second = FindKeyForBucket(map, bucket, first + 1);

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));

        map.Emplace(first, 100);
        map.Emplace(second, 200);

        EXPECT_EQ(map.Size(), 2);
        EXPECT_EQ(GetBucketSize(map, bucket), 2);

        auto first_it = map.Find(first);

        ASSERT_TRUE(first_it);
        EXPECT_EQ(first_it.GetValue(), 100);

        auto second_it = map.Find(second);

        ASSERT_TRUE(second_it);
        EXPECT_EQ(second_it.GetValue(), 200);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Subscript_ShouldReturnExistingValue) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node));

        EXPECT_CALL(alloc, Free(&node));

        Map map(alloc);

        map.Emplace(10, 100);

        EXPECT_EQ(map[10], 100);
        EXPECT_EQ(map.Size(), 1);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Subscript_ShouldAllowModifyingExistingValue) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node));

        EXPECT_CALL(alloc, Free(&node));

        Map map(alloc);

        map.Emplace(10, 100);
        map[10] = 200;

        EXPECT_EQ(map[10], 200);
        EXPECT_EQ(map.Find(10).GetValue(), 200);
        EXPECT_EQ(map.Size(), 1);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Erase_ShouldRemoveExistingEntry) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[2]{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));

        Map map(alloc);

        map.Emplace(10, 100);
        map.Emplace(20, 200);

        map.Erase(10);

        EXPECT_EQ(map.Size(), 1);
        EXPECT_FALSE(map.Find(10));

        ASSERT_TRUE(map.Find(20));
        EXPECT_EQ(map[20], 200);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Erase_ShouldRemoveMiddleEntryFromBucket) {
        using Map = HashMap<int, int, 1>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[3]{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]))
            .WillOnce(Return(&nodes[2]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));
        EXPECT_CALL(alloc, Free(&nodes[2]));

        Map map(alloc);

        map.Emplace(1, 10);
        map.Emplace(2, 20);
        map.Emplace(3, 30);

        map.Erase(2);

        EXPECT_EQ(map.Size(), 2);
        EXPECT_FALSE(map.Find(2));

        ASSERT_TRUE(map.Find(1));
        EXPECT_EQ(map[1], 10);

        ASSERT_TRUE(map.Find(3));
        EXPECT_EQ(map[3], 30);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Erase_ShouldRemoveHeadAndTailEntries) {
        using Map = HashMap<int, int, 1>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[3]{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]))
            .WillOnce(Return(&nodes[2]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));
        EXPECT_CALL(alloc, Free(&nodes[2]));

        Map map(alloc);

        map.Emplace(1, 10);
        map.Emplace(2, 20);
        map.Emplace(3, 30);

        map.Erase(1);

        EXPECT_EQ(map.Size(), 2);
        EXPECT_FALSE(map.Find(1));

        map.Erase(3);

        EXPECT_EQ(map.Size(), 1);
        EXPECT_FALSE(map.Find(3));

        ASSERT_TRUE(map.Find(2));
        EXPECT_EQ(map[2], 20);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Entries_ShouldIterateAllEntriesInBucketOrder) {
        using Map = HashMap<int, int, 7>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[3]{};

        Map map(alloc);

        const int first = FindKeyForBucket(map, 2);
        const int second = FindKeyForBucket(map, 2, first + 1);
        const int last = FindKeyForBucket(map, 6);

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]))
            .WillOnce(Return(&nodes[2]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));
        EXPECT_CALL(alloc, Free(&nodes[2]));

        map.Emplace(last, 300);
        map.Emplace(first, 100);
        map.Emplace(second, 200);

        auto it = map.Entries();

        // Bucket 2: first, then second (insertion order).
        ASSERT_TRUE(it);
        EXPECT_EQ(it.GetKey(), first);
        EXPECT_EQ(it.GetValue(), 100);

        it = it.Next();

        ASSERT_TRUE(it);
        EXPECT_EQ(it.GetKey(), second);
        EXPECT_EQ(it.GetValue(), 200);

        // Bucket 6: last.
        it = it.Next();

        ASSERT_TRUE(it);
        EXPECT_EQ(it.GetKey(), last);
        EXPECT_EQ(it.GetValue(), 300);

        EXPECT_FALSE(it.Next());
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Iterator_ShouldAllowModifyingEntryValue) {
        using Map = HashMap<int, int, 4>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node));

        EXPECT_CALL(alloc, Free(&node));

        Map map(alloc);

        map.Emplace(10, 100);

        auto it = map.Entries();

        ASSERT_TRUE(it);

        it.GetValue() = 500;

        EXPECT_EQ(map[10], 500);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Clear_ShouldRemoveAllEntries) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[3]{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]))
            .WillOnce(Return(&nodes[2]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));
        EXPECT_CALL(alloc, Free(&nodes[2]));

        Map map(alloc);

        map.Emplace(1, 10);
        map.Emplace(2, 20);
        map.Emplace(3, 30);

        map.Clear();

        EXPECT_EQ(map.Size(), 0);
        EXPECT_FALSE(map.Find(1));
        EXPECT_FALSE(map.Find(2));
        EXPECT_FALSE(map.Find(3));
        EXPECT_FALSE(map.Entries());
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Clear_ShouldAllowSubsequentInsertion) {
        using Map = HashMap<int, int, 4>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node))
            .WillOnce(Invoke([&node]() -> Node* {
            node = Node{};
            return &node;
                }));

        EXPECT_CALL(alloc, Free(&node))
            .Times(2);

        Map map(alloc);

        map.Emplace(1, 10);
        map.Clear();

        map.Emplace(2, 20);

        EXPECT_EQ(map.Size(), 1);
        EXPECT_FALSE(map.Find(1));

        ASSERT_TRUE(map.Find(2));
        EXPECT_EQ(map[2], 20);
    }

    TEST_F(HashMap_Fixtures, ValidScenarios_Size_ShouldTrackInsertionsAndRemovals) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[2]{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));

        Map map(alloc);

        EXPECT_EQ(map.Size(), 0);

        map.Emplace(1, 10);
        EXPECT_EQ(map.Size(), 1);

        map.Emplace(2, 20);
        EXPECT_EQ(map.Size(), 2);

        map.Erase(1);
        EXPECT_EQ(map.Size(), 1);

        map.Clear();
        EXPECT_EQ(map.Size(), 0);
    }

    // ---------------------------------------------------------
    // Error handling
    // ---------------------------------------------------------

    TEST_F(HashMap_Fixtures, ErrorHandling_Emplace_ShouldNotChangeSizeWhenAllocationFails) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(nullptr));

        Map map(alloc);

        map.Emplace(10, 100);

        EXPECT_EQ(map.Size(), 0);
        EXPECT_FALSE(map.Find(10));
    }

    TEST_F(HashMap_Fixtures, ErrorHandling_Emplace_ShouldRecoverAfterAllocationFailure) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(nullptr))
            .WillOnce(Return(&node));

        EXPECT_CALL(alloc, Free(&node));

        Map map(alloc);

        map.Emplace(10, 100);

        EXPECT_EQ(map.Size(), 0);

        map.Emplace(10, 100);

        EXPECT_EQ(map.Size(), 1);
        EXPECT_EQ(map[10], 100);
    }

    TEST_F(HashMap_Fixtures, ErrorHandling_AllocatorExhaustion_ShouldNotInsertAdditionalEntries) {
        using Map = HashMap<int, int, 4>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[2]{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]))
            .WillOnce(Return(nullptr));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));

        Map map(alloc);

        map.Emplace(1, 10);
        map.Emplace(2, 20);

        EXPECT_EQ(map.Size(), 2);

        map.Emplace(3, 30);

        EXPECT_EQ(map.Size(), 2);
        EXPECT_FALSE(map.Find(3));
    }

    TEST_F(HashMap_Fixtures, ErrorHandling_Erase_ShouldNotChangeSizeForMissingKey) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node));

        EXPECT_CALL(alloc, Free(&node));

        Map map(alloc);

        map.Emplace(10, 100);
        map.Erase(20);

        EXPECT_EQ(map.Size(), 1);
        EXPECT_EQ(map[10], 100);
    }

    // ---------------------------------------------------------
    // Edge cases
    // ---------------------------------------------------------

    TEST_F(HashMap_Fixtures, EdgeCases_Entries_EmptyMapShouldReturnInvalidIterator) {
        using Map = HashMap<int, int, 8>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Map map(alloc);

        auto it = map.Entries();

        EXPECT_FALSE(it);
        EXPECT_FALSE(it.Next());
    }

    TEST_F(HashMap_Fixtures, EdgeCases_Iterator_NextShouldReturnInvalidForInvalidIterator) {
        using Map = HashMap<int, int, 4>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Map map(alloc);

        typename Map::Iterator it{};

        EXPECT_FALSE(it);
        EXPECT_FALSE(it.Next());
    }

    TEST_F(HashMap_Fixtures, EdgeCases_Entries_ShouldSkipEmptyBucketsAtBeginning) {
        using Map = HashMap<int, int, 7>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        Map map(alloc);

        const int key = FindKeyForBucket(map, 4);

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node));

        EXPECT_CALL(alloc, Free(&node));

        map.Emplace(key, 100);

        auto it = map.Entries();

        ASSERT_TRUE(it);
        EXPECT_EQ(it.GetKey(), key);
        EXPECT_EQ(it.GetValue(), 100);
    }

    TEST_F(HashMap_Fixtures, EdgeCases_Iterator_NextShouldSkipConsecutiveEmptyBuckets) {
        using Map = HashMap<int, int, 7>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[2]{};

        Map map(alloc);

        const int first = FindKeyForBucket(map, 1);
        const int last = FindKeyForBucket(map, 6);

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));

        map.Emplace(first, 100);
        map.Emplace(last, 200);

        auto it = map.Entries();

        ASSERT_TRUE(it);
        EXPECT_EQ(it.GetKey(), first);

        it = it.Next();

        ASSERT_TRUE(it);
        EXPECT_EQ(it.GetKey(), last);

        EXPECT_FALSE(it.Next());
    }

    TEST_F(HashMap_Fixtures, EdgeCases_SingleBucket_ShouldHandleMultipleCollisions) {
        using Map = HashMap<int, int, 1>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[4]{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]))
            .WillOnce(Return(&nodes[2]))
            .WillOnce(Return(&nodes[3]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));
        EXPECT_CALL(alloc, Free(&nodes[2]));
        EXPECT_CALL(alloc, Free(&nodes[3]));

        Map map(alloc);

        map.Emplace(1, 10);
        map.Emplace(2, 20);
        map.Emplace(3, 30);
        map.Emplace(4, 40);

        EXPECT_EQ(map.Size(), 4);
        EXPECT_EQ(GetBucketSize(map, 0), 4);

        EXPECT_EQ(map[1], 10);
        EXPECT_EQ(map[2], 20);
        EXPECT_EQ(map[3], 30);
        EXPECT_EQ(map[4], 40);
    }

    TEST_F(HashMap_Fixtures, EdgeCases_SingleEntry_ShouldIterateAndTerminate) {
        using Map = HashMap<int, int, 1>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node));

        EXPECT_CALL(alloc, Free(&node));

        Map map(alloc);

        map.Emplace(1, 10);

        auto it = map.Entries();

        ASSERT_TRUE(it);
        EXPECT_EQ(it.GetKey(), 1);
        EXPECT_EQ(it.GetValue(), 10);

        EXPECT_FALSE(it.Next());
    }

    TEST_F(HashMap_Fixtures, EdgeCases_Erase_LastEntryShouldMakeMapEmpty) {
        using Map = HashMap<int, int, 4>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node));

        EXPECT_CALL(alloc, Free(&node));

        Map map(alloc);

        map.Emplace(1, 10);
        map.Erase(1);

        EXPECT_EQ(map.Size(), 0);
        EXPECT_FALSE(map.Find(1));
        EXPECT_FALSE(map.Entries());
    }

    TEST_F(HashMap_Fixtures, EdgeCases_Erase_ShouldAllowReusingReleasedStorage) {
        using Map = HashMap<int, int, 1>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node node{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&node))
            .WillOnce(Invoke([&node]() -> Node* {
            node = Node{};
            return &node;
                }));

        EXPECT_CALL(alloc, Free(&node))
            .Times(2);

        Map map(alloc);

        map.Emplace(1, 10);
        map.Erase(1);

        EXPECT_EQ(map.Size(), 0);

        map.Emplace(2, 20);

        EXPECT_EQ(map.Size(), 1);
        EXPECT_EQ(map[2], 20);
    }

    TEST_F(HashMap_Fixtures, EdgeCases_Destructor_ShouldReleaseAllAllocatedEntries) {
        using Map = HashMap<int, int, 4>;
        using Node = typename Map::BucketListItem;

        StrictMock<StackAllocMock<Node>> alloc;
        Node nodes[3]{};

        EXPECT_CALL(alloc, Alloc())
            .WillOnce(Return(&nodes[0]))
            .WillOnce(Return(&nodes[1]))
            .WillOnce(Return(&nodes[2]));

        EXPECT_CALL(alloc, Free(&nodes[0]));
        EXPECT_CALL(alloc, Free(&nodes[1]));
        EXPECT_CALL(alloc, Free(&nodes[2]));

        {
            Map map(alloc);

            map.Emplace(1, 10);
            map.Emplace(2, 20);
            map.Emplace(3, 30);
        }
    }
}
