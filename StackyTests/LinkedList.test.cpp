#include "pch.h"
#include "Stacky/StackAlloc.h"
#include "Stacky/LinkedList.h"

class LinkedList_Fixtures : public ::testing::Test {
protected:
    template <class Item>
    typename LinkedList<Item>::ListItem* GetIteratorItem(typename LinkedList<Item>::Iterator& it) {
        return it.m_item;
    }

    template <class Item>
    typename LinkedList<Item>::ListItem* GetListHead(LinkedList<Item>& list) {
        return list.m_head;
    }

    template <class Item>
    typename LinkedList<Item>::ListItem* GetListTail(LinkedList<Item>& list) {
        return list.m_tail;
    }
};

namespace LinkedList_Tests {
    template <class Item>
    class StackAllocMock : public IStackAlloc<Item> {
    public:
        MOCK_METHOD(uint16_t, Available, (), (override));
        MOCK_METHOD(Item*, Alloc, (), (override));
        MOCK_METHOD(void, Free, (Item* item_ptr), (override));
    };

    // Valid scenarios
    TEST_F(LinkedList_Fixtures, ValidScenarios_Ctor_NewListShouldBeEmpty) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t> list(mock);
        
        EXPECT_EQ(list.Size(), 0);
        EXPECT_EQ(GetListHead(list), nullptr);
        EXPECT_EQ(GetListTail(list), nullptr);
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_Create_ShouldCallAlloc) {
        using ::testing::Return;

        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t> list(mock);
        
        LinkedList<uint16_t>::ListItem item_mock[3];
        uint16_t index = 0;
        
        EXPECT_CALL(mock, Alloc()).Times(3).WillRepeatedly([&item_mock, &index]() {
            return &item_mock[index++];
        });        
        
        list.Append(3);
        list.Prepend(1);
        list.InsertAfter(list.Head(), 2);
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_Delete_ShouldCallFree) {
        using ::testing::_;
        using ::testing::Return;

        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t> list(mock);

        LinkedList<uint16_t>::ListItem item_mock[4];
        uint16_t index = 0;

        EXPECT_CALL(mock, Alloc()).Times(4).WillRepeatedly([&item_mock, &index]() {
            return &item_mock[index++];
        });

        for (int i = 0; i < 4; ++i) {            
            list.Append(1 + i);
        }

        for (int i = 0; i < 4; ++i) {
            EXPECT_CALL(mock, Free(&item_mock[i])).Times(1);
        }

        list.DeleteAndPrev(list.Tail().Prev());
        list.DeleteAndNext(list.Head().Next());
        list.DeleteTail();
        list.DeleteHead();
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_Dtor_ShouldCallFree) {
        using ::testing::_;
        using ::testing::Return;

        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        auto list_ptr = std::make_unique<LinkedList<uint16_t>>(mock);

        LinkedList<uint16_t>::ListItem item_mock[4];
        uint16_t index = 0;

        EXPECT_CALL(mock, Alloc()).Times(4).WillRepeatedly([&item_mock, &index]() {
            return &item_mock[index++];
        });

        for (int i = 0; i < 4; ++i) {
            list_ptr->Append(1 + i);
        }

        for (int i = 0; i < 4; ++i) {
            EXPECT_CALL(mock, Free(&item_mock[i])).Times(1);
        }

        list_ptr.reset();
    }
}