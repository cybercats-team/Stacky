#include "pch.h"
#include "Stacky/Hash.h"

class Fnv1a_Fixtures : public ::testing::Test {
protected:
    using Fnv1a = Stacky::Fnv1a;

    static uint32_t HashBytes(const uint8_t* first, uint32_t count) {
        return Fnv1a::HashBytes(first, count);
    }

    static uint32_t HashBytes(const signed char* first, uint32_t count) {
        return Fnv1a::HashBytes(first, count);
    }

    static uint32_t HashBytes(const char* first, uint32_t count) {
        return Fnv1a::HashBytes(first, count);
    }

    static uint32_t HashBytes(const char* first) {
        return Fnv1a::HashBytes(first);
    }

    static uint32_t HashBytes(const float_t* first, uint32_t count) {
        return Fnv1a::HashBytes(first, count);
    }

    static uint32_t HashBytes(const double_t* first, uint32_t count) {
        return Fnv1a::HashBytes(first, count);
    }
};

namespace Fnv1a_Tests {
    using namespace Stacky;

    // Valid scenarios

    TEST_F(Fnv1a_Fixtures, ValidScenarios_Uint8Array_HashesExactlyCountBytes) {
        const uint8_t data[] = {
            0x61, 0x00, 0x62
        };

        EXPECT_EQ(HashBytes(data, 3), 0x10F3ABD2U);
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_SignedCharArray_HashesExactlyCountBytes) {
        const signed char data[] = {
            -1, 0, 1
        };

        const uint8_t expected[] = {
            0xFF, 0x00, 0x01
        };

        EXPECT_EQ(
            HashBytes(data, 3),
            HashBytes(expected, 3)
        );
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_SignedCharArray_InterpretsNegativeValuesAsUnsignedBytes) {
        const signed char data[] = {
            -128, -1, 0, 127
        };

        const uint8_t expected[] = {
            0x80, 0xFF, 0x00, 0x7F
        };

        EXPECT_EQ(HashBytes(data, 4), 0x79AFE6CDU);
        EXPECT_EQ(HashBytes(data, 4), HashBytes(expected, 4));
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_CharArray_StopsAtNullTerminator) {
        const char data[] = {
            'a', '\0', 'b'
        };

        EXPECT_EQ(HashBytes(data, 3), 0xE40C292CU);
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_CharArray_StopsAtCount) {
        const char data[] = "foobar";

        EXPECT_EQ(HashBytes(data, 3), 0xA9F37ED7U);
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_CharArray_StopsAtNullTerminatorBeforeCount) {
        const char data[] = "foobar";

        EXPECT_EQ(HashBytes(data, 7), 0xBF9CF968U);
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_NullTerminatedString_HashesEntireString) {
        EXPECT_EQ(HashBytes("foobar"), 0xBF9CF968U);
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_NullTerminatedString_HashesSingleCharacter) {
        EXPECT_EQ(HashBytes("a"), 0xE40C292CU);
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_FloatArray_HashesExactlyCountValues) {
        const float_t data[] = {
            1.0F, 2.0F, 3.0F
        };

        EXPECT_EQ(
            HashBytes(data, 2),
            HashBytes(
                reinterpret_cast<const uint8_t*>(data),
                static_cast<uint32_t>(2 * sizeof(float_t))
            )
        );
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_FloatArray_AccumulatesHashAcrossAllValues) {
        const float_t data[] = {
            1.0F, 2.0F, 3.0F
        };

        EXPECT_EQ(
            HashBytes(data, 3),
            HashBytes(
                reinterpret_cast<const uint8_t*>(data),
                static_cast<uint32_t>(sizeof(data))
            )
        );
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_FloatArray_ProcessesZeroAsAValue) {
        const float_t data[] = {
            1.0F, 0.0F, 2.0F
        };

        EXPECT_EQ(
            HashBytes(data, 3),
            HashBytes(
                reinterpret_cast<const uint8_t*>(data),
                static_cast<uint32_t>(sizeof(data))
            )
        );
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_FloatArray_SingleValueMatchesBinaryHash) {
        const float_t data[] = { 1.0F };

        EXPECT_EQ(
            HashBytes(data, 1),
            HashBytes(
                reinterpret_cast<const uint8_t*>(data),
                static_cast<uint32_t>(sizeof(float_t))
            )
        );
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_DoubleArray_HashesExactlyCountValues) {
        const double_t data[] = {
            1.0, 2.0, 3.0
        };

        EXPECT_EQ(
            HashBytes(data, 2),
            HashBytes(
                reinterpret_cast<const uint8_t*>(data),
                static_cast<uint32_t>(2 * sizeof(double_t))
            )
        );
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_DoubleArray_AccumulatesHashAcrossAllValues) {
        const double_t data[] = {
            1.0, 2.0, 3.0
        };

        EXPECT_EQ(
            HashBytes(data, 3),
            HashBytes(
                reinterpret_cast<const uint8_t*>(data),
                static_cast<uint32_t>(sizeof(data))
            )
        );
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_DoubleArray_ProcessesZeroAsAValue) {
        const double_t data[] = {
            1.0, 0.0, 2.0
        };

        EXPECT_EQ(
            HashBytes(data, 3),
            HashBytes(
                reinterpret_cast<const uint8_t*>(data),
                static_cast<uint32_t>(sizeof(data))
            )
        );
    }

    TEST_F(Fnv1a_Fixtures, ValidScenarios_DoubleArray_SingleValueMatchesBinaryHash) {
        const double_t data[] = { 1.0 };

        EXPECT_EQ(
            HashBytes(data, 1),
            HashBytes(
                reinterpret_cast<const uint8_t*>(data),
                static_cast<uint32_t>(sizeof(double_t))
            )
        );
    }

    // Error handling

    // Fnv1a is a private helper and assumes valid input pointers.
    // Invalid pointers are therefore outside the scope of these tests.

    // Edge cases

    TEST_F(Fnv1a_Fixtures, EdgeCases_Uint8Array_ZeroCountReturnsOffsetBasis) {
        const uint8_t data[] = { 0x61 };

        EXPECT_EQ(HashBytes(data, 0), 0x811C9DC5U);
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_SignedCharArray_ZeroCountReturnsOffsetBasis) {
        const signed char data[] = { 1 };

        EXPECT_EQ(HashBytes(data, 0), 0x811C9DC5U);
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_CharArray_ZeroCountReturnsOffsetBasis) {
        const char data[] = "a";

        EXPECT_EQ(HashBytes(data, 0), 0x811C9DC5U);
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_NullTerminatedString_EmptyStringReturnsOffsetBasis) {
        EXPECT_EQ(HashBytes(""), 0x811C9DC5U);
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_CharArray_LeadingNullReturnsOffsetBasis) {
        const char data[] = {
            '\0', 'a', 'b'
        };

        EXPECT_EQ(HashBytes(data, 3), 0x811C9DC5U);
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_Uint8Array_ZeroByteIsHashed) {
        const uint8_t data[] = {
            0x00
        };

        EXPECT_EQ(HashBytes(data, 1), 0x050C5D1FU);
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_SignedCharArray_ZeroByteIsHashed) {
        const signed char data[] = {
            0
        };

        EXPECT_EQ(HashBytes(data, 1), 0x050C5D1FU);
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_FloatArray_ZeroCountReturnsOffsetBasis) {
        const float_t data[] = { 1.0F };

        EXPECT_EQ(HashBytes(data, 0), 0x811C9DC5U);
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_FloatArray_NormalizesNegativeZero) {
        const float_t positive_zero[] = { 0.0F };
        const float_t negative_zero[] = { -0.0F };

        EXPECT_EQ(
            HashBytes(positive_zero, 1),
            HashBytes(negative_zero, 1)
        );
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_FloatArray_NormalizesNegativeZeroWithinArray) {
        const float_t positive_zero[] = {
            1.0F, 0.0F, 2.0F
        };

        const float_t negative_zero[] = {
            1.0F, -0.0F, 2.0F
        };

        EXPECT_EQ(
            HashBytes(positive_zero, 3),
            HashBytes(negative_zero, 3)
        );
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_FloatArray_NegativeZeroOnlyReturnsNormalizedHash) {
        const float_t data[] = { -0.0F };
        const float_t normalized[] = { 0.0F };

        EXPECT_EQ(
            HashBytes(data, 1),
            HashBytes(normalized, 1)
        );
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_DoubleArray_ZeroCountReturnsOffsetBasis) {
        const double_t data[] = { 1.0 };

        EXPECT_EQ(HashBytes(data, 0), 0x811C9DC5U);
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_DoubleArray_NormalizesNegativeZero) {
        const double_t positive_zero[] = { 0.0 };
        const double_t negative_zero[] = { -0.0 };

        EXPECT_EQ(
            HashBytes(positive_zero, 1),
            HashBytes(negative_zero, 1)
        );
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_DoubleArray_NormalizesNegativeZeroWithinArray) {
        const double_t positive_zero[] = {
            1.0, 0.0, 2.0
        };

        const double_t negative_zero[] = {
            1.0, -0.0, 2.0
        };

        EXPECT_EQ(
            HashBytes(positive_zero, 3),
            HashBytes(negative_zero, 3)
        );
    }

    TEST_F(Fnv1a_Fixtures, EdgeCases_DoubleArray_NegativeZeroOnlyReturnsNormalizedHash) {
        const double_t data[] = { -0.0 };
        const double_t normalized[] = { 0.0 };

        EXPECT_EQ(
            HashBytes(data, 1),
            HashBytes(normalized, 1)
        );
    }
}