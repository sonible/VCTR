/*
  ==============================================================================
    DO NOT ALTER OR REMOVE COPYRIGHT NOTICES OR THIS FILE HEADER.

    Copyright 2022- by sonible GmbH.

    This file is part of VCTR - Versatile Container Templates Reconceptualized.

    VCTR is free software: you can redistribute it and/or modify
    it under the terms of the GNU Lesser General Public License version 3
    only, as published by the Free Software Foundation.

    VCTR is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU Lesser General Public License version 3 for more details.

    You should have received a copy of the GNU Lesser General Public License
    version 3 along with VCTR.  If not, see <https://www.gnu.org/licenses/>.
  ==============================================================================
*/

#include <vctr_test_utils/vctr_split_complex_test_common.h>

template <class T, class Result, class Expected>
void requireMultiplyAccumulateResult (const Result& result, const Expected& expected)
{
    if constexpr (vctr::is::realOrComplexFloatNumber<T>)
        REQUIRE_THAT (result, vctr::Equals (expected).withEpsilon (0.0001));
    else
        REQUIRE_THAT (result, vctr::Equals (expected));
}

TEMPLATE_PRODUCT_TEST_CASE ("MultiplyAccumulate", "[VCTR][Expressions][multiplyAccumulate]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    vctr::Array<ElementType, 10> xElementWise;
    for (size_t i = 0; i < 10; ++i)
        xElementWise[i] = (srcA[i] * srcB[i]) + srcC[i];

    SECTION ("Container sources")
    {
        const vctr::Vector x = filter << vctr::multiplyAccumulate (srcA, srcB, srcC);
        requireMultiplyAccumulateResult<ElementType> (x, xElementWise);
    }

    SECTION ("Accumulated source is an expression without SIMD support")
    {
        const vctr::Vector x = filter << vctr::multiplyAccumulate (srcA, srcB, vctr::transformedBy ([] (ElementType v) { return v; }) << srcC);
        requireMultiplyAccumulateResult<ElementType> (x, xElementWise);
    }

    SECTION ("All sources are expressions with SIMD support")
    {
        // The source expressions' SIMD prepare functions get inlined into the one of the outer expression
        vctr::Array<ElementType, 10> expected;
        for (size_t i = 0; i < 10; ++i)
            expected[i] = (srcA[i] * srcB[i]) + (srcC[i] + srcD[i]);

        const vctr::Vector x = filter << vctr::multiplyAccumulate (srcA * ElementType (1), srcB + ElementType (0), srcC + srcD);
        requireMultiplyAccumulateResult<ElementType> (x, expected);
    }

    SECTION ("Destination is a source")
    {
        vctr::Vector x = srcC;
        x = filter << vctr::multiplyAccumulate (srcA, srcB, x);
        requireMultiplyAccumulateResult<ElementType> (x, xElementWise);

        vctr::Vector y = srcA;
        y = filter << vctr::multiplyAccumulate (y, srcB, srcC);
        requireMultiplyAccumulateResult<ElementType> (y, xElementWise);
    }
}

TEMPLATE_PRODUCT_TEST_CASE ("MultiplySubtract", "[VCTR][Expressions][multiplyAccumulate]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t) )
{
    VCTR_TEST_DEFINES (10)

    vctr::Array<ElementType, 10> xElementWise;
    for (size_t i = 0; i < 10; ++i)
        xElementWise[i] = srcC[i] - (srcA[i] * srcB[i]);

    SECTION ("Container sources")
    {
        const vctr::Vector x = filter << vctr::multiplySubtract (srcA, srcB, srcC);
        requireMultiplyAccumulateResult<ElementType> (x, xElementWise);
    }

    SECTION ("Subtracted-from source is an expression without SIMD support")
    {
        const vctr::Vector x = filter << vctr::multiplySubtract (srcA, srcB, vctr::transformedBy ([] (ElementType v) { return v; }) << srcC);
        requireMultiplyAccumulateResult<ElementType> (x, xElementWise);
    }

    SECTION ("All sources are expressions with SIMD support")
    {
        // The source expressions' SIMD prepare functions get inlined into the one of the outer expression
        vctr::Array<ElementType, 10> expected;
        for (size_t i = 0; i < 10; ++i)
            expected[i] = (srcC[i] + srcD[i]) - (srcA[i] * srcB[i]);

        const vctr::Vector x = filter << vctr::multiplySubtract (srcA * ElementType (1), srcB + ElementType (0), srcC + srcD);
        requireMultiplyAccumulateResult<ElementType> (x, expected);
    }
}

TEMPLATE_PRODUCT_TEST_CASE ("MultiplyAccumulate and MultiplySubtract wrap around for unsigned values", "[VCTR][Expressions][multiplyAccumulate]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (uint32_t) )
{
    VCTR_TEST_DEFINES_IN_RANGE (0, 100000, 12)

    // Products of values up to 100000 exceed the uint32 range, and most of them exceed the subtracted-from value too.
    // Spans starting at index 1 of the Vectors are unaligned and not SIMD extended. With 11 elements, the evaluation
    // ends with a scalar tail after the last full SIMD register.
    auto aStorage = srcA;
    auto bStorage = srcB;
    auto cStorage = srcC;
    const auto a = aStorage.subSpan (1);
    const auto b = bStorage.subSpan (1);
    const auto c = cStorage.subSpan (1);
    REQUIRE (a.size() == 11);

    // Extremes at positions evaluated by SIMD registers and by the scalar tail loop
    constexpr auto max = std::numeric_limits<ElementType>::max();
    a[0] = max; b[0] = 2;   c[0] = 5;
    a[5] = max; b[5] = max; c[5] = max;
    a[6] = 0;   b[6] = max; c[6] = 0;
    a[10] = 3;  b[10] = 7;  c[10] = 20;

    vctr::Array<ElementType, 11> expectedAccumulate, expectedSubtract;
    for (size_t i = 0; i < 11; ++i)
    {
        expectedAccumulate[i] = ElementType (a[i] * b[i] + c[i]);
        expectedSubtract[i] = ElementType (c[i] - a[i] * b[i]);
    }

    SECTION ("Container sources")
    {
        const vctr::Vector accumulate = filter << vctr::multiplyAccumulate (a, b, c);
        const vctr::Vector subtract = filter << vctr::multiplySubtract (a, b, c);

        REQUIRE_THAT (accumulate, vctr::Equals (expectedAccumulate));
        REQUIRE_THAT (subtract, vctr::Equals (expectedSubtract));
    }

    SECTION ("All sources are expressions with SIMD support")
    {
        const vctr::Vector accumulate = filter << vctr::multiplyAccumulate (a * ElementType (1), b + ElementType (0), c + ElementType (0));
        const vctr::Vector subtract = filter << vctr::multiplySubtract (a * ElementType (1), b + ElementType (0), c + ElementType (0));

        REQUIRE_THAT (accumulate, vctr::Equals (expectedAccumulate));
        REQUIRE_THAT (subtract, vctr::Equals (expectedSubtract));
    }
}

TEMPLATE_PRODUCT_TEST_CASE ("MultiplyAccumulate and MultiplySubtract of 8 and 16 bit integers", "[VCTR][Expressions][multiplyAccumulate]", (VCTR_ALL_EVALUATION_STRATEGIES), (int8_t, uint8_t, int16_t, uint16_t))
{
    using ElementType = typename TestType::ElementType;
    [[maybe_unused]] constexpr auto& filter = TestType::filter;

    const vctr::Vector<ElementType> a { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
    const vctr::Vector<ElementType> b { 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
    const vctr::Vector<ElementType> c { 3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5 };

    // operator[] must not leak the promoted int, filters would narrow it implicitly then
    static_assert (std::same_as<decltype (vctr::multiplyAccumulate (a, b, c)[0]), ElementType>);
    static_assert (std::same_as<decltype (vctr::multiplySubtract (a, b, c)[0]), ElementType>);

    const vctr::Vector mac = filter << vctr::multiplyAccumulate (a, b, c);
    const vctr::Vector msub = filter << vctr::multiplySubtract (a, b, c);

    REQUIRE_THAT (mac, vctr::EqualsMappedBy ([] (ElementType x, ElementType y, ElementType z) { return ElementType (x * y + z); }, a, b, c));
    REQUIRE_THAT (msub, vctr::EqualsMappedBy ([] (ElementType x, ElementType y, ElementType z) { return ElementType (z - x * y); }, a, b, c));
}

TEMPLATE_TEST_CASE ("SplitComplex multiplyAccumulate and multiplySubtract", "[VCTR][Expressions][SplitComplex][multiplyAccumulate]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    const auto mac = [] (auto a, auto b, auto c, auto) { return a * b + c; };
    const auto msub = [] (auto a, auto b, auto c, auto) { return c - a * b; };

    SECTION ("Free functions")
    {
        const vctr::SplitComplexVector<TestType> macResult = vctr::multiplyAccumulate (splitA, splitB, splitC);
        requireChainResult (macResult, srcA, srcB, srcC, srcD, mac);

        const vctr::SplitComplexVector<TestType> msubResult = vctr::multiplySubtract (splitA, splitB, splitC);
        requireChainResult (msubResult, srcA, srcB, srcC, srcD, msub);

        // Expressions and spans as operands
        const vctr::SplitComplexSpan<const TestType> spanB (splitB);
        const vctr::SplitComplexVector<TestType> macOfExpressions = vctr::multiplyAccumulate (splitA + splitD, spanB, splitC * splitD);
        requireChainResult (macOfExpressions, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return (a + d) * b + c * d; });
    }

    SECTION ("Compound assignment with a product of other sources")
    {
        auto x = splitC;
        x += splitA * splitB;
        requireChainResult (x, srcA, srcB, srcC, srcD, mac);

        auto y = splitC;
        y -= splitA * splitB;
        requireChainResult (y, srcA, srcB, srcC, srcD, msub);

        // Through a span, with an expression as factor
        auto zData = splitC;
        vctr::SplitComplexSpan<TestType> z (zData);
        z += (splitA + splitD) * splitB;
        requireChainResult (zData, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return c + (a + d) * b; });
    }
}
