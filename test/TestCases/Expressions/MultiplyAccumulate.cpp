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

#include <vctr_test_utils/vctr_test_common.h>

template <class T, class Result, class Expected>
void requireMultiplyAccumulateResult (const Result& result, const Expected& expected)
{
    if constexpr (vctr::is::realFloatNumber<T>)
        REQUIRE_THAT (result, vctr::Equals (expected).withEpsilon (0.0001));
    else
        REQUIRE_THAT (result, vctr::Equals (expected));
}

TEMPLATE_PRODUCT_TEST_CASE ("MultiplyAccumulate", "[VCTR][Expressions][multiplyAccumulate]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t) )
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
    VCTR_TEST_DEFINES_IN_RANGE (0, 100000, 11)

    // Products of values up to 100000 exceed the uint32 range, and most of them exceed the subtracted-from value too
    auto a = srcA;
    auto b = srcB;
    auto c = srcC;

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
