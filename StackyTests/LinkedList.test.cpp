#include "pch.h"
#include <memory>
#include "Stacky/StackAlloc.h"
#include "Stacky/LinkedList.h"

class LinkedList_Fixtures : public ::testing::Test {
protected:
    template <class Item>
    using LinkedList = Stacky::LinkedList<Item>;

    template <class Item>
    using BasicLinkedList = Stacky::BasicLinkedList<Item>;

    template <class Item>
    typename LinkedList<Item>::ListItem* GetIteratorItem(typename LinkedList<Item>::Iterator& it) {
        return it.m_item;
    }

    template <class Item>
    typename LinkedList<Item>::ListItem* GetListHead(BasicLinkedList<Item>& list) {
        return list.m_head;
    }

    template <class Item>
    typename LinkedList<Item>::ListItem* GetListTail(BasicLinkedList<Item>& list) {
        return list.m_tail;
    }

    template <class Item>
    void AssertList(LinkedList<Item>& list, std::initializer_list<Item> items) {
        auto list_it = list.Head();
        auto items_it = items.begin();
        
        EXPECT_EQ(items.size(), list.Size());

        while (list_it) {
            EXPECT_EQ(*list_it, *items_it);

            list_it = list_it.Next();
            ++items_it;
        }
    }
};

namespace LinkedList_Tests {
    using namespace Stacky;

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

    TEST_F(LinkedList_Fixtures, ValidScenarios_Clear_ShouldCallFreeSetZeroSizeAndHeadTailNullptr) {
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

        EXPECT_NE(GetListHead(list), nullptr);
        EXPECT_NE(GetListTail(list), nullptr);
        AssertList<uint16_t>(list, { 1, 2, 3, 4 });

        for (int i = 0; i < 4; ++i) {
            EXPECT_CALL(mock, Free(&item_mock[i])).Times(1);
        }

        list.Clear();

        EXPECT_EQ(GetListHead(list), nullptr);
        EXPECT_EQ(GetListTail(list), nullptr);
        EXPECT_EQ(list.Size(), 0);
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_Create_ShouldIncreaseSize) {
        using ::testing::Return;

        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t> list(mock);

        LinkedList<uint16_t>::ListItem item_mock[4];
        uint16_t index = 0;

        EXPECT_CALL(mock, Alloc()).Times(4).WillRepeatedly([&item_mock, &index]() {
            return &item_mock[index++];
        });

        uint16_t size = list.Size();
        for (int i = 0; i < 4; i++) {
            list.Append(1 + i);
            uint16_t new_size = list.Size();

            EXPECT_EQ(new_size - size, 1);
            size = new_size;
        }
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_Delete_ShouldDecreaseSize) {
        using ::testing::Return;

        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t> list(mock);

        LinkedList<uint16_t>::ListItem item_mock[4];
        uint16_t index = 0;

        EXPECT_CALL(mock, Alloc()).Times(4).WillRepeatedly([&item_mock, &index]() {
            return &item_mock[index++];
        });

        for (int i = 0; i < 4; i++) {
            list.Append(1 + i);
        }

        uint16_t size = list.Size();        
        auto assert_size = [&size, &list]() {
            uint16_t new_size = list.Size();
            EXPECT_EQ(new_size - size, -1);
            size = new_size;
        };

        list.DeleteAndPrev(list.Tail().Prev());
        assert_size();

        list.DeleteAndNext(list.Head().Next());
        assert_size();

        list.DeleteTail();
        assert_size();

        list.DeleteHead();
        assert_size();
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_ShouldIterate) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[10];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(10).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        for (int i = 0; i < 10; i++) {
            list.Append(1 + i);
        }

        AssertList<uint16_t>(list, { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 });
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_ShouldIterateReverse) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[10];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(10).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        for (int i = 0; i < 10; i++) {
            list.Append(1 + i);
        }

        uint16_t value = 10;
        auto it = list.Tail();

        while (it) {
            EXPECT_EQ(value, *it);
            it = it.Prev();
            value--;
        }
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_ShouldDeleteHead) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[5];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(5).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        for (int i = 0; i < 5; i++) {
            list.Append(1 + i);
        }

        list.DeleteHead();
        AssertList<uint16_t>(list, { 2, 3, 4, 5 });
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_ShouldDeleteTail) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[5];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(5).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        for (int i = 0; i < 5; i++) {
            list.Append(1 + i);
        }

        list.DeleteTail();
        AssertList<uint16_t>(list, { 1, 2, 3, 4 });
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_ShouldDeleteAtPosition) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[5];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(5).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        for (int i = 0; i < 5; i++) {
            list.Append(1 + i);
        }

        list.DeleteAndNext(list.Head().Next());
        list.DeleteAndPrev(list.Tail().Prev());
        AssertList<uint16_t>(list, { 1, 3, 5 });
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_ShouldInsertAtPosition) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[5];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(5).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);        
        list.Append(1);
        list.Append(3);
        list.Append(5);        

        list.InsertAfter(list.Head(), 2);
        list.InsertBefore(list.Tail(), 4);
        AssertList<uint16_t>(list, { 1, 2, 3, 4, 5 }); 
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_AppendPrepend_ShouldReturnIterator) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[2];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(2).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);       
        auto it1 = list.Prepend(1);
        auto it2 = list.Append(2);
        
        EXPECT_EQ(1, *it1);
        EXPECT_EQ(2, *it2);

        EXPECT_EQ(*(it2.Prev()), 1);
        EXPECT_EQ(*(it1.Next()), 2);
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_InsertAfterBefore_ShouldReturnIterator) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[4];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(4).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        list.Append(1);
        list.Append(4);
        
        auto it1 = list.InsertAfter(list.Head(), 2);
        auto it2 = list.InsertBefore(list.Tail(), 3);

        EXPECT_EQ(2, *it1);
        EXPECT_EQ(3, *it2);

        EXPECT_EQ(*(it2.Prev()), 2);
        EXPECT_EQ(*(it2.Next()), 4);
        
        EXPECT_EQ(*(it1.Next()), 3);
        EXPECT_EQ(*(it1.Prev()), 1);
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_Delete_ShouldReturnPrevNextIterator) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[5];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(5).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        for (int i = 0; i < 5; ++i) {
            list.Append(1 + i);
        }

        EXPECT_EQ(*list.DeleteAndNext(list.Head().Next()), 3);
        EXPECT_EQ(*list.DeleteAndPrev(list.Tail().Prev()), 3);
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_DeleteHeadTail_ShouldReturnPrevNextIterator) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[3];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(3).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        for (int i = 0; i < 3; ++i) {
            list.Append(1 + i);
        }

        EXPECT_EQ(*list.DeleteHead(), 2);
        EXPECT_EQ(*list.DeleteTail(), 2);
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_Delete_ShouldIterateAndFilter) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[5];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(5).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        for (int i = 0; i < 5; ++i) {
            list.Append(1 + i);
        }

        auto it = list.Head();
        while (it) {
            if (0 == (*it % 2)) {
                it = list.DeleteAndNext(it);
                continue;
            }

            it = it.Next();
        }

        AssertList<uint16_t>(list, { 1, 3, 5 });
    }

    TEST_F(LinkedList_Fixtures, ValidScenarios_Delete_ShouldIterateReverseAndFilter) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[5];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(5).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        for (int i = 0; i < 5; ++i) {
            list.Append(1 + i);
        }

        auto it = list.Tail();
        while (it) {
            if (*it % 2) {
                it = list.DeleteAndPrev(it);
                continue;
            }

            it = it.Prev();
        }

        AssertList<uint16_t>(list, { 2, 4 });
    }

    // Error Handling
    TEST_F(LinkedList_Fixtures, ErrorHandling_Create_ShouldReturnNullIteratorIfAllocFailed) {
        using ::testing::Return;

        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t> list(mock);

        EXPECT_CALL(mock, Alloc()).WillOnce(Return(nullptr));

        auto it = list.Append(1);
        EXPECT_FALSE(it);
    }

    TEST_F(LinkedList_Fixtures, ErrorHandling_Create_ShouldNotIncreaseSizeIfAllocFailed) {
        using ::testing::Return;

        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t> list(mock);

        EXPECT_CALL(mock, Alloc()).WillOnce(Return(nullptr));

        auto it = list.Append(1);
        EXPECT_EQ(list.Size(), 0);
    }

    // Edge cases
    TEST_F(LinkedList_Fixtures, EdgeCases_AppendPrepend_ShouldSetHeadTailOnEmptyList) {
        using ::testing::Return;

        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t> list(mock);
        LinkedList<uint16_t>::ListItem single_item{};

        EXPECT_CALL(mock, Alloc()).Times(2).WillRepeatedly(Return(&single_item));

        auto it = list.Append(1);
        EXPECT_EQ(GetIteratorItem<uint16_t>(it), GetListHead(list));
        EXPECT_EQ(GetIteratorItem<uint16_t>(it), GetListTail(list));
        list.DeleteTail();

        it = list.Prepend(2);
        EXPECT_EQ(GetIteratorItem<uint16_t>(it), GetListHead(list));
        EXPECT_EQ(GetIteratorItem<uint16_t>(it), GetListTail(list));
        list.DeleteHead();
    }

    TEST_F(LinkedList_Fixtures, EdgeCases_DeleteHeadTail_ShouldSetHeadTailNullRemovingLastItem) {
        using ::testing::Return;

        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t> list(mock);
        LinkedList<uint16_t>::ListItem single_item{};

        EXPECT_CALL(mock, Alloc()).Times(2).WillRepeatedly(Return(&single_item));

        list.Append(1);      
        list.DeleteHead();
        EXPECT_EQ(GetListHead(list), nullptr);
        EXPECT_EQ(GetListTail(list), nullptr);

        list.Prepend(2);
        list.DeleteTail();
        EXPECT_EQ(GetListHead(list), nullptr);
        EXPECT_EQ(GetListTail(list), nullptr);
    }

    TEST_F(LinkedList_Fixtures, EdgeCases_InsertAtHeadTailShouldAppendPrepend) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[4];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(4).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        list.Append(2);
        list.Append(3);

        list.InsertBefore(list.Head(), 1);
        list.InsertAfter(list.Tail(), 4);
        AssertList<uint16_t>(list, { 1, 2, 3, 4 });
    }

    TEST_F(LinkedList_Fixtures, EdgeCases_DeleteAtHeadTailPositionShouldDeleteHeadTail) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[4];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(4).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        list.Append(1);
        list.Append(2);
        list.Append(3);
        list.Append(4);

        list.DeleteAndNext(list.Head());
        list.DeleteAndPrev(list.Tail());
        list.DeleteAndPrev(list.Head());
        list.DeleteAndNext(list.Tail());

        EXPECT_EQ(list.Size(), 0);
    }

    TEST_F(LinkedList_Fixtures, EdgeCases_DeleteLastItemShouldReturnNullIterator) {
        StackAllocMock<LinkedList<uint16_t>::ListItem> mock{};
        LinkedList<uint16_t>::ListItem item_mock[2];

        uint16_t index = 0;
        EXPECT_CALL(mock, Alloc()).Times(2).WillRepeatedly([&index, &item_mock]() {
            return &item_mock[index++];
        });

        LinkedList<uint16_t> list(mock);
        
        list.Append(2);
        EXPECT_FALSE(list.DeleteTail());

        list.Prepend(1);
        EXPECT_FALSE(list.DeleteHead());
    }
}