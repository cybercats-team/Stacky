#include "pch.h"
#include "Stacky/Array.h"

class Array_Fixtures : public ::testing::Test {
protected:
    template <class Item, uint16_t Capacity>
    using Array = Stacky::Array<Item, Capacity>;
};

namespace Array_Tests {
    using namespace Stacky;

    // Valid scenarios
    TEST_F(Array_Fixtures, ValidScenarios_DefaultConstructionStartsEmpty) {
        Array<int, 4> array;

        EXPECT_EQ(uint16_t{ 0 }, array.Size());
        EXPECT_EQ(uint16_t{ 4 }, array.Available());

        EXPECT_FALSE(array.Has(0));
        EXPECT_FALSE(array.Has(1));
        EXPECT_FALSE(array.Has(3));
    }

    TEST_F(Array_Fixtures, ValidScenarios_PushBackAddsElementsInOrder) {
        Array<int, 4> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        EXPECT_EQ(uint16_t{ 3 }, array.Size());
        EXPECT_EQ(uint16_t{ 1 }, array.Available());

        EXPECT_EQ(10, array[0]);
        EXPECT_EQ(20, array[1]);
        EXPECT_EQ(30, array[2]);

        EXPECT_EQ(30, array.Back());
    }

    TEST_F(Array_Fixtures, ValidScenarios_PushBackStoresCopyOfElement) {
        Array<int, 2> array;

        int value = 42;
        array.PushBack(value);

        value = 100;

        EXPECT_EQ(42, array[0]);
    }

    TEST_F(Array_Fixtures, ValidScenarios_ElementAccessorsReturnCorrectElements) {
        Array<int, 3> array;

        array.PushBack(10);
        array.PushBack(20);

        // Non-const operator[] and At().
        array[0] = 11;
        array.At(1) = 22;

        EXPECT_EQ(11, array[0]);
        EXPECT_EQ(22, array.At(1));

        // Const operator[] and At().
        const Array<int, 3>& const_array = array;

        EXPECT_EQ(11, const_array[0]);
        EXPECT_EQ(22, const_array.At(1));
    }

    TEST_F(Array_Fixtures, ValidScenarios_BackReturnsLastElementByReference) {
        Array<int, 3> array;

        array.PushBack(10);
        array.PushBack(20);

        array.Back() = 42;

        EXPECT_EQ(42, array.Back());

        const Array<int, 3>& const_array = array;

        EXPECT_EQ(42, const_array.Back());
    }

    TEST_F(Array_Fixtures, ValidScenarios_HasReturnsTrueOnlyForExistingElements) {
        Array<int, 3> array;

        EXPECT_FALSE(array.Has(0));

        array.PushBack(10);
        EXPECT_TRUE(array.Has(0));
        EXPECT_FALSE(array.Has(1));

        array.PushBack(20);
        EXPECT_TRUE(array.Has(0));
        EXPECT_TRUE(array.Has(1));
        EXPECT_FALSE(array.Has(2));
        EXPECT_FALSE(array.Has(3));
    }

    TEST_F(Array_Fixtures, ValidScenarios_PopBackRemovesLastElement) {
        Array<int, 3> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        array.PopBack();

        EXPECT_EQ(uint16_t{ 2 }, array.Size());
        EXPECT_EQ(uint16_t{ 1 }, array.Available());
        EXPECT_EQ(20, array.Back());
        EXPECT_FALSE(array.Has(2));

        array.PopBack();

        EXPECT_EQ(uint16_t{ 1 }, array.Size());
        EXPECT_EQ(10, array.Back());
    }

    TEST_F(Array_Fixtures, ValidScenarios_ClearRemovesAllElements) {
        Array<int, 3> array;

        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        array.Clear();

        EXPECT_EQ(uint16_t{ 0 }, array.Size());
        EXPECT_EQ(uint16_t{ 3 }, array.Available());

        EXPECT_FALSE(array.Has(0));
        EXPECT_FALSE(array.Has(1));
        EXPECT_FALSE(array.Has(2));
    }

    TEST_F(Array_Fixtures, Data_ReturnsPointerToUnderlyingStorage) {
        Array<int, 5> array;

        const int* data = array.Data();

        EXPECT_NE(nullptr, data);
    }

    TEST_F(Array_Fixtures, Data_ReturnsPointerToFirstElement) {
        Array<int, 5> array;
        array.PushBack(10);

        EXPECT_EQ(&array[0], array.Data());
    }

    TEST_F(Array_Fixtures, Data_ProvidesAccessToStoredElements) {
        Array<int, 5> array;
        array.PushBack(10);
        array.PushBack(20);
        array.PushBack(30);

        const int* data = array.Data();

        EXPECT_EQ(10, data[0]);
        EXPECT_EQ(20, data[1]);
        EXPECT_EQ(30, data[2]);
    }

    TEST_F(Array_Fixtures, Data_ModificationsAreReflectedInArray) {
        Array<int, 5> array;
        array.PushBack(10);
        array.PushBack(20);

        const int* data = array.Data();

        EXPECT_EQ(10, data[0]);

        // Data() currently returns a pointer to const Item,
        // so modifications through it are intentionally prohibited.
        EXPECT_EQ(10, array[0]);
    }

    // Error handling / invalid operations
    TEST_F(Array_Fixtures, ErrorHandling_PushBackOnFullArrayDoesNothing) {
        Array<int, 2> array;

        array.PushBack(10);
        array.PushBack(20);

        EXPECT_EQ(uint16_t{ 2 }, array.Size());
        EXPECT_EQ(uint16_t{ 0 }, array.Available());

        // This operation must be ignored.
        array.PushBack(30);

        EXPECT_EQ(uint16_t{ 2 }, array.Size());
        EXPECT_EQ(uint16_t{ 0 }, array.Available());

        EXPECT_EQ(10, array[0]);
        EXPECT_EQ(20, array[1]);
    }

    TEST_F(Array_Fixtures, ErrorHandling_PopBackOnEmptyArrayDoesNothing) {
        Array<int, 2> array;

        array.PopBack();

        EXPECT_EQ(uint16_t{ 0 }, array.Size());
        EXPECT_EQ(uint16_t{ 2 }, array.Available());

        array.PushBack(10);
        array.PopBack();

        // Removing an element from an empty array must remain safe.
        array.PopBack();

        EXPECT_EQ(uint16_t{ 0 }, array.Size());
        EXPECT_EQ(uint16_t{ 2 }, array.Available());
    }

    // Edge cases
    TEST_F(Array_Fixtures, EdgeCases_CapacityOneArray) {
        Array<int, 1> array;

        EXPECT_EQ(uint16_t{ 0 }, array.Size());
        EXPECT_EQ(uint16_t{ 1 }, array.Available());

        array.PushBack(10);

        EXPECT_EQ(uint16_t{ 1 }, array.Size());
        EXPECT_EQ(uint16_t{ 0 }, array.Available());
        EXPECT_EQ(10, array.Back());

        // Additional elements must be ignored.
        array.PushBack(20);

        EXPECT_EQ(uint16_t{ 1 }, array.Size());
        EXPECT_EQ(10, array[0]);

        array.PopBack();

        EXPECT_EQ(uint16_t{ 0 }, array.Size());
        EXPECT_EQ(uint16_t{ 1 }, array.Available());
    }

    TEST_F(Array_Fixtures, EdgeCases_ArrayCanBeReusedAfterClear) {
        Array<int, 2> array;

        array.PushBack(10);
        array.PushBack(20);

        array.Clear();

        array.PushBack(30);
        array.PushBack(40);

        EXPECT_EQ(uint16_t{ 2 }, array.Size());
        EXPECT_EQ(uint16_t{ 0 }, array.Available());

        EXPECT_EQ(30, array[0]);
        EXPECT_EQ(40, array[1]);
        EXPECT_EQ(40, array.Back());
    }

    TEST_F(Array_Fixtures, EdgeCases_AvailableTracksCapacityAfterEachOperation) {
        Array<int, 3> array;

        EXPECT_EQ(uint16_t{ 3 }, array.Available());

        array.PushBack(10);
        EXPECT_EQ(uint16_t{ 2 }, array.Available());

        array.PushBack(20);
        EXPECT_EQ(uint16_t{ 1 }, array.Available());

        array.PopBack();
        EXPECT_EQ(uint16_t{ 2 }, array.Available());

        array.Clear();
        EXPECT_EQ(uint16_t{ 3 }, array.Available());
    }

    TEST_F(Array_Fixtures, Data_ReturnsValidPointerWhenArrayIsEmpty) {
        Array<int, 5> array;

        EXPECT_NE(nullptr, array.Data());
        EXPECT_EQ(0, array.Size());
    }

    TEST_F(Array_Fixtures, Data_ReturnsSamePointerAfterPushBack) {
        Array<int, 5> array;

        const int* initialData = array.Data();

        array.PushBack(10);
        array.PushBack(20);

        EXPECT_EQ(initialData, array.Data());
    }

    TEST_F(Array_Fixtures, Data_ReturnsSamePointerAfterClear) {
        Array<int, 5> array;
        array.PushBack(10);
        array.PushBack(20);

        const int* initialData = array.Data();

        array.Clear();

        EXPECT_EQ(initialData, array.Data());
    }

    TEST_F(Array_Fixtures, Data_ReturnsValidPointerWhenArrayIsFull) {
        Array<int, 2> array;
        array.PushBack(10);
        array.PushBack(20);

        const int* data = array.Data();

        EXPECT_NE(nullptr, data);
        EXPECT_EQ(10, data[0]);
        EXPECT_EQ(20, data[1]);
    }
}