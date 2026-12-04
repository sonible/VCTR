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
