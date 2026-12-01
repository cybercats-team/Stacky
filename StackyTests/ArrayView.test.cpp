
#include "pch.h"
#include "Stacky/ArrayView.h"

class ArrayView_Fixtures : public ::testing::Test {
protected:
    template <class Item, uint16_t Capacity>
    using ArrayView = Stacky::ArrayView<Item, Capacity>;
};

namespace ArrayView_Tests {
    using namespace Stacky;

    // Valid scenarios

    TEST_F(ArrayView_Fixtures, ValidScenarios_DefaultConstruction) {
        ArrayView<int, 5> array;

        EXPECT_EQ(array.Size(), 0U);
        EXPECT_EQ(array.Available(), 5U);
        EXPECT_FALSE(array.Has(0));
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_PushBack) {
        ArrayView<int, 5> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        ASSERT_EQ(array.Size(), 3U);
        EXPECT_EQ(array.Available(), 2U);

        EXPECT_EQ(array[0], 10);
        EXPECT_EQ(array[1], 20);
        EXPECT_EQ(array[2], 30);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_PushFront) {
        ArrayView<int, 5> array;

        array.PushFront(30);
        array.PushFront(20);
        array.PushFront(10);

        ASSERT_EQ(array.Size(), 3U);
        EXPECT_EQ(array.Available(), 2U);

        EXPECT_EQ(array[0], 10);
        EXPECT_EQ(array[1], 20);
        EXPECT_EQ(array[2], 30);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_PopFront) {
        ArrayView<int, 5> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        array.PopFront();

        ASSERT_EQ(array.Size(), 2U);
        EXPECT_EQ(array.Available(), 3U);

        EXPECT_EQ(array[0], 20);
        EXPECT_EQ(array[1], 30);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_PopBack) {
        ArrayView<int, 5> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        array.PopBack();

        ASSERT_EQ(array.Size(), 2U);
        EXPECT_EQ(array.Available(), 3U);

        EXPECT_EQ(array[0], 10);
        EXPECT_EQ(array[1], 20);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_MixedFrontAndBackOperations) {
        ArrayView<int, 5> array;

        array.PushBack(20);
        array.PushBack(30);
        array.PushFront(10);
        array.PushBack(40);
        array.PushFront(0);

        ASSERT_EQ(array.Size(), 5U);

        EXPECT_EQ(array[0], 0);
        EXPECT_EQ(array[1], 10);
        EXPECT_EQ(array[2], 20);
        EXPECT_EQ(array[3], 30);
        EXPECT_EQ(array[4], 40);

        array.PopFront();
        array.PopBack();

        ASSERT_EQ(array.Size(), 3U);

        EXPECT_EQ(array[0], 10);
        EXPECT_EQ(array[1], 20);
        EXPECT_EQ(array[2], 30);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_PushFrontWrapsStartAround) {
        ArrayView<int, 4> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        // m_start wraps from 0 to Capacity - 1.
        array.PushFront(5);

        ASSERT_EQ(array.Size(), 4U);

        EXPECT_EQ(array[0], 5);
        EXPECT_EQ(array[1], 10);
        EXPECT_EQ(array[2], 20);
        EXPECT_EQ(array[3], 30);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_PopFrontWrapsStartAround) {
        ArrayView<int, 4> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);
        array.PushBack(40);

        array.PopFront();
        array.PopFront();
        array.PopFront();

        ASSERT_EQ(array.Size(), 1U);
        EXPECT_EQ(array.Front(), 40);

        // m_start wraps from Capacity - 1 to 0.
        array.PopFront();

        EXPECT_EQ(array.Size(), 0U);

        // Verify that insertion works after the wrap-around.
        array.PushBack(50);

        ASSERT_EQ(array.Size(), 1U);
        EXPECT_EQ(array[0], 50);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_PushBackWrapsPhysicalStorage) {
        ArrayView<int, 5> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);
        array.PushBack(40);
        array.PushBack(50);

        array.PopFront();
        array.PopFront();
        array.PopFront();

        // Logical contents: 40, 50.
        // Physical insertion position wraps to index 0.
        array.PushBack(60);
        array.PushBack(70);

        ASSERT_EQ(array.Size(), 4U);

        EXPECT_EQ(array[0], 40);
        EXPECT_EQ(array[1], 50);
        EXPECT_EQ(array[2], 60);
        EXPECT_EQ(array[3], 70);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_PushFrontAndBackAfterMultipleWrapArounds) {
        ArrayView<int, 5> array;

        for (int i = 1; i <= 5; ++i) {
            array.PushBack(i);
        }

        array.PopFront();
        array.PopFront();
        array.PopFront();

        array.PushBack(6);
        array.PushBack(7);

        array.PopFront();
        array.PopFront();

        array.PushFront(5);
        array.PushBack(8);

        ASSERT_EQ(array.Size(), 4U);

        EXPECT_EQ(array[0], 5);
        EXPECT_EQ(array[1], 6);
        EXPECT_EQ(array[2], 7);
        EXPECT_EQ(array[3], 8);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_ElementAccess) {
        ArrayView<int, 5> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        EXPECT_EQ(array[0], 10);
        EXPECT_EQ(array[1], 20);
        EXPECT_EQ(array[2], 30);

        EXPECT_EQ(array.At(0), 10);
        EXPECT_EQ(array.At(1), 20);
        EXPECT_EQ(array.At(2), 30);

        array[1] = 25;
        array.At(2) = 35;

        EXPECT_EQ(array[1], 25);
        EXPECT_EQ(array[2], 35);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_ConstElementAccess) {
        ArrayView<int, 5> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        const ArrayView<int, 5>& constArray = array;

        EXPECT_EQ(constArray[0], 10);
        EXPECT_EQ(constArray[1], 20);
        EXPECT_EQ(constArray[2], 30);

        EXPECT_EQ(constArray.At(0), 10);
        EXPECT_EQ(constArray.At(1), 20);
        EXPECT_EQ(constArray.At(2), 30);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_FrontAndBackAccess) {
        ArrayView<int, 5> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        EXPECT_EQ(array.Front(), 10);
        EXPECT_EQ(array.Back(), 30);

        array.Front() = 5;
        array.Back() = 35;

        EXPECT_EQ(array[0], 5);
        EXPECT_EQ(array[2], 35);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_ConstFrontAndBackAccess) {
        ArrayView<int, 5> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        const ArrayView<int, 5>& constArray = array;

        EXPECT_EQ(constArray.Front(), 10);
        EXPECT_EQ(constArray.Back(), 30);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_Has) {
        ArrayView<int, 5> array;

        EXPECT_FALSE(array.Has(0));

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        EXPECT_TRUE(array.Has(0));
        EXPECT_TRUE(array.Has(1));
        EXPECT_TRUE(array.Has(2));

        EXPECT_FALSE(array.Has(3));
        EXPECT_FALSE(array.Has(4));
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_Clear) {
        ArrayView<int, 5> array;

        array.PushFront(10);
        array.PushBack(20);
        array.PushFront(5);

        array.Clear();

        EXPECT_EQ(array.Size(), 0U);
        EXPECT_EQ(array.Available(), 5U);
        EXPECT_FALSE(array.Has(0));

        array.PushBack(100);

        EXPECT_EQ(array.Size(), 1U);
        EXPECT_EQ(array[0], 100);
    }

    // Error handling

    TEST_F(ArrayView_Fixtures, ValidScenarios_PushBackWhenFull) {
        ArrayView<int, 3> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        array.PushBack(40);

        EXPECT_EQ(array.Size(), 3U);
        EXPECT_EQ(array.Available(), 0U);

        EXPECT_EQ(array[0], 10);
        EXPECT_EQ(array[1], 20);
        EXPECT_EQ(array[2], 30);
    }

    TEST_F(ArrayView_Fixtures, ValidScenarios_PushFrontWhenFull) {
        ArrayView<int, 3> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        array.PushFront(40);

        EXPECT_EQ(array.Size(), 3U);
        EXPECT_EQ(array.Available(), 0U);

        EXPECT_EQ(array[0], 10);
        EXPECT_EQ(array[1], 20);
        EXPECT_EQ(array[2], 30);
    }

    // Edge cases

    TEST_F(ArrayView_Fixtures, EdgeCases_CapacityOne) {
        ArrayView<int, 1> array;

        EXPECT_EQ(array.Size(), 0U);
        EXPECT_EQ(array.Available(), 1U);

        array.PushBack(10);

        EXPECT_EQ(array.Size(), 1U);
        EXPECT_EQ(array[0], 10);

        // Full container: insertion must have no effect.
        array.PushFront(20);
        array.PushBack(30);

        EXPECT_EQ(array.Size(), 1U);
        EXPECT_EQ(array[0], 10);

        array.PopFront();

        EXPECT_EQ(array.Size(), 0U);

        array.PushFront(40);

        EXPECT_EQ(array.Size(), 1U);
        EXPECT_EQ(array[0], 40);
    }

    TEST_F(ArrayView_Fixtures, EdgeCases_ReuseAfterRemovingAllElements) {
        ArrayView<int, 4> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        array.PopFront();
        array.PopFront();
        array.PopFront();

        EXPECT_EQ(array.Size(), 0U);

        array.PushBack(100);
        array.PushFront(50);

        ASSERT_EQ(array.Size(), 2U);

        EXPECT_EQ(array[0], 50);
        EXPECT_EQ(array[1], 100);
    }

}
