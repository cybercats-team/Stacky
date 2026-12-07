#include "pch.h"
#include "Stacky/Hash.h"

class Hash_Fixtures : public ::testing::Test {
protected:
    template <typename T>
    using Hash = Stacky::Hash<T>;

    template <typename T>
    using DefaultHashImpl = Stacky::DefaultHashImpl<T>;
};

namespace Hash_Tests {
    using namespace Stacky;

    // Valid scenarios

    // DefaultHashImpl

    TEST_F(Hash_Fixtures, ValidScenarios_DefaultHashImpl_Uint8ValueHashesObjectRepresentation) {
        const uint8_t value = 0x61;

        EXPECT_EQ(DefaultHashImpl<uint8_t>{}(value), 0xE40C292CU);
    }

    TEST_F(Hash_Fixtures, ValidScenarios_DefaultHashImpl_Uint8ArrayHashesCompleteRepresentation) {
        const uint8_t data[] = {
            0x61, 0x00, 0x62
        };

        EXPECT_EQ(DefaultHashImpl<uint8_t>{}(data), 0x10F3ABD2U);
    }

    TEST_F(Hash_Fixtures, ValidScenarios_DefaultHashImpl_CharArrayHashesNullBytes) {
        const char data[] = {
            'a', '\0', 'b'
        };

        EXPECT_EQ(DefaultHashImpl<char>{}(data), 0x10F3ABD2U);
    }

    TEST_F(Hash_Fixtures, ValidScenarios_DefaultHashImpl_ArrayHashesAllElements) {
        const uint8_t data[] = {
            0x01, 0x02, 0x03, 0x04
        };

        const uint8_t prefix[] = {
            0x01, 0x02
        };

        EXPECT_NE(
            DefaultHashImpl<uint8_t>{}(data),
            DefaultHashImpl<uint8_t>{}(prefix)
        );
    }

    // Hash - generic implementation

    TEST_F(Hash_Fixtures, ValidScenarios_GenericHash_Uint8ValueUsesDefaultImplementation) {
        const uint8_t value = 0x61;

        EXPECT_EQ(Hash<uint8_t>{}(value), 0xE40C292CU);
        EXPECT_EQ(
            Hash<uint8_t>{}(value),
            DefaultHashImpl<uint8_t>{}(value)
        );
    }

    TEST_F(Hash_Fixtures, ValidScenarios_GenericHash_Uint8ArrayUsesDefaultImplementation) {
        const uint8_t data[] = {
            0x61, 0x00, 0x62
        };

        EXPECT_EQ(Hash<uint8_t>{}(data), 0x10F3ABD2U);
        EXPECT_EQ(
            Hash<uint8_t>{}(data),
            DefaultHashImpl<uint8_t>{}(data)
        );
    }

    TEST_F(Hash_Fixtures, ValidScenarios_GenericHash_Uint16ValueUsesDefaultImplementation) {
        const uint16_t value = 0x1234;

        EXPECT_EQ(
            Hash<uint16_t>{}(value),
            DefaultHashImpl<uint16_t>{}(value)
        );
    }

    TEST_F(Hash_Fixtures, ValidScenarios_GenericHash_Uint16ArrayUsesDefaultImplementation) {
        const uint16_t data[] = {
            0x1234, 0x5678, 0x9ABC
        };

        EXPECT_EQ(
            Hash<uint16_t>{}(data),
            DefaultHashImpl<uint16_t>{}(data)
        );
    }

    // Hash - character specialization

    TEST_F(Hash_Fixtures, ValidScenarios_CharHash_SingleCharacterHashesObjectRepresentation) {
        const char value = 'a';

        EXPECT_EQ(Hash<char>{}(value), 0xE40C292CU);
    }

    TEST_F(Hash_Fixtures, ValidScenarios_CharHash_ArrayStopsAtNullTerminator) {
        const char data[] = {
            'a', '\0', 'b'
        };

        EXPECT_EQ(Hash<char>{}(data), 0xE40C292CU);
    }

    TEST_F(Hash_Fixtures, ValidScenarios_CharHash_ArrayStopsAtArrayBoundary) {
        const char data[] = {
            'f', 'o', 'o'
        };

        EXPECT_EQ(Hash<char>{}(data), 0xA9F37ED7U);
    }

    TEST_F(Hash_Fixtures, ValidScenarios_CharHash_ArrayMatchesNullTerminatedString) {
        const char data[] = "foobar";

        EXPECT_EQ(
            Hash<char>{}(data),
            Hash<const char*>{}("foobar")
        );
    }

    // Hash - null-terminated string specialization

    TEST_F(Hash_Fixtures, ValidScenarios_ConstCharPointerHash_HashesEntireString) {
        const char* value = "foobar";

        EXPECT_EQ(Hash<const char*>{}(value), 0xBF9CF968U);
    }

    TEST_F(Hash_Fixtures, ValidScenarios_ConstCharPointerHash_HashesSingleCharacter) {
        const char* value = "a";

        EXPECT_EQ(Hash<const char*>{}(value), 0xE40C292CU);
    }

    TEST_F(Hash_Fixtures, ValidScenarios_ConstCharPointerHash_StopsAtFirstNullTerminator) {
        const char data[] = {
            'a', '\0', 'b', '\0'
        };

        const char* value = data;

        EXPECT_EQ(Hash<const char*>{}(value), 0xE40C292CU);
    }

    // Hash - floating-point specializations

    TEST_F(Hash_Fixtures, ValidScenarios_FloatHash_SingleValueMatchesDefaultImplementation) {
        const float_t value = 1.5F;

        EXPECT_EQ(
            Hash<float_t>{}(value),
            DefaultHashImpl<float_t>{}(value)
        );
    }

    TEST_F(Hash_Fixtures, ValidScenarios_FloatHash_ArrayMatchesDefaultImplementation) {
        const float_t data[] = {
            1.0F, 2.0F, 3.0F
        };

        EXPECT_EQ(
            Hash<float_t>{}(data),
            DefaultHashImpl<float_t>{}(data)
        );
    }

    TEST_F(Hash_Fixtures, ValidScenarios_DoubleHash_SingleValueMatchesDefaultImplementation) {
        const double_t value = 1.5;

        EXPECT_EQ(
            Hash<double_t>{}(value),
            DefaultHashImpl<double_t>{}(value)
        );
    }

    TEST_F(Hash_Fixtures, ValidScenarios_DoubleHash_ArrayMatchesDefaultImplementation) {
        const double_t data[] = {
            1.0, 2.0, 3.0
        };

        EXPECT_EQ(
            Hash<double_t>{}(data),
            DefaultHashImpl<double_t>{}(data)
        );
    }

    // Error handling

    // Hash<const char*> requires a valid null-terminated string.
    // DefaultHashImpl and generic Hash assume valid object representations.
    // Invalid pointers and invalid object representations are outside
    // the scope of these tests.

    // Edge cases

    // DefaultHashImpl

    TEST_F(Hash_Fixtures, EdgeCases_DefaultHashImpl_Uint8ArrayHashesZeroBytes) {
        const uint8_t data[] = {
            0x00
        };

        EXPECT_EQ(DefaultHashImpl<uint8_t>{}(data), 0x050C5D1FU);
    }

    // Generic Hash

    TEST_F(Hash_Fixtures, EdgeCases_GenericHash_Uint8ZeroValueHashesObjectRepresentation) {
        const uint8_t value = 0x00;

        EXPECT_EQ(Hash<uint8_t>{}(value), 0x050C5D1FU);
    }

    TEST_F(Hash_Fixtures, EdgeCases_GenericHash_Uint8ArrayHashesZeroBytes) {
        const uint8_t data[] = {
            0x00, 0x00, 0x00
        };

        EXPECT_EQ(
            Hash<uint8_t>{}(data),
            DefaultHashImpl<uint8_t>{}(data)
        );
    }

    // Character hashing

    TEST_F(Hash_Fixtures, EdgeCases_CharHash_EmptyArrayReturnsOffsetBasis) {
        const char data[] = "";

        EXPECT_EQ(Hash<char>{}(data), 0x811C9DC5U);
    }

    TEST_F(Hash_Fixtures, EdgeCases_CharHash_LeadingNullReturnsOffsetBasis) {
        const char data[] = {
            '\0', 'a', 'b'
        };

        EXPECT_EQ(Hash<char>{}(data), 0x811C9DC5U);
    }

    TEST_F(Hash_Fixtures, EdgeCases_ConstCharPointerHash_EmptyStringReturnsOffsetBasis) {
        const char* value = "";

        EXPECT_EQ(Hash<const char*>{}(value), 0x811C9DC5U);
    }

    TEST_F(Hash_Fixtures, EdgeCases_ConstCharPointerHash_LeadingNullReturnsOffsetBasis) {
        const char data[] = {
            '\0', 'a', 'b', '\0'
        };

        const char* value = data;

        EXPECT_EQ(Hash<const char*>{}(value), 0x811C9DC5U);
    }

    // Floating-point hashing

    TEST_F(Hash_Fixtures, EdgeCases_FloatHash_PositiveZeroAndNegativeZeroHaveSameHash) {
        const float_t positive_zero = 0.0F;
        const float_t negative_zero = -0.0F;

        EXPECT_EQ(
            Hash<float_t>{}(positive_zero),
            Hash<float_t>{}(negative_zero)
        );
    }

    TEST_F(Hash_Fixtures, EdgeCases_FloatHash_ArrayNormalizesNegativeZero) {
        const float_t positive_zero[] = {
            1.0F, 0.0F, 2.0F
        };

        const float_t negative_zero[] = {
            1.0F, -0.0F, 2.0F
        };

        EXPECT_EQ(
            Hash<float_t>{}(positive_zero),
            Hash<float_t>{}(negative_zero)
        );
    }

    TEST_F(Hash_Fixtures, EdgeCases_FloatHash_ZeroArrayElementIsNormalized) {
        const float_t data[] = {
            -0.0F
        };

        const float_t normalized[] = {
            0.0F
        };

        EXPECT_EQ(
            Hash<float_t>{}(data),
            Hash<float_t>{}(normalized)
        );
    }

    TEST_F(Hash_Fixtures, EdgeCases_DoubleHash_PositiveZeroAndNegativeZeroHaveSameHash) {
        const double_t positive_zero = 0.0;
        const double_t negative_zero = -0.0;

        EXPECT_EQ(
            Hash<double_t>{}(positive_zero),
            Hash<double_t>{}(negative_zero)
        );
    }

    TEST_F(Hash_Fixtures, EdgeCases_DoubleHash_ArrayNormalizesNegativeZero) {
        const double_t positive_zero[] = {
            1.0, 0.0, 2.0
        };

        const double_t negative_zero[] = {
            1.0, -0.0, 2.0
        };

        EXPECT_EQ(
            Hash<double_t>{}(positive_zero),
            Hash<double_t>{}(negative_zero)
        );
    }

    TEST_F(Hash_Fixtures, EdgeCases_DoubleHash_ZeroArrayElementIsNormalized) {
        const double_t data[] = {
            -0.0
        };

        const double_t normalized[] = {
            0.0
        };

        EXPECT_EQ(
            Hash<double_t>{}(data),
            Hash<double_t>{}(normalized)
        );
    }
}