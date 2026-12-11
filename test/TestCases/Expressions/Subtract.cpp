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

template <class T>
T subtraction (T a, T b) { return a - b; }

TEMPLATE_PRODUCT_TEST_CASE ("Subtraction", "[VCTR][Expressions][subtract]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, uint32_t, int64_t, uint64_t, std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const auto c = srcC[0];

    const vctr::Vector constantMinusVec = filter << (c - srcA);
    const vctr::Vector vecMinusConstant = filter << (srcA - c);
    const vctr::Vector vecMinusVec = filter << (srcA - srcB);

    REQUIRE_THAT (constantMinusVec, vctr::EqualsTransformedBy<subtraction> (c, srcA));
    REQUIRE_THAT (vecMinusConstant, vctr::EqualsTransformedBy<subtraction> (srcA, c));
    REQUIRE_THAT (vecMinusVec, vctr::EqualsTransformedBy<subtraction> (srcA, srcB));

    // The vector sources below are expressions themselves, so their SIMD prepare functions get inlined into this one
    const vctr::Vector constantMinusExpression = filter << (c - (srcA + srcB));
    const vctr::Vector expressionMinusConstant = filter << ((srcA + srcB) - c);

    REQUIRE_THAT (constantMinusExpression, vctr::EqualsMappedBy ([&] (ElementType a, ElementType b) { return ElementType (c - (a + b)); }, srcA, srcB));
    REQUIRE_THAT (expressionMinusConstant, vctr::EqualsMappedBy ([&] (ElementType a, ElementType b) { return ElementType ((a + b) - c); }, srcA, srcB));
}

TEMPLATE_PRODUCT_TEST_CASE ("Subtraction in place", "[VCTR][Expressions][subtract]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, uint32_t, int64_t, uint64_t, std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const auto c = srcC[0];

    auto diff1 = srcA;
    auto diff2 = srcA;

    diff1 -= srcB;
    diff2 -= c;

    REQUIRE_THAT (diff1, vctr::EqualsTransformedBy<subtraction> (srcA, srcB).withEpsilon());
    REQUIRE_THAT (diff2, vctr::EqualsTransformedBy<subtraction> (srcA, c).withEpsilon());
}

TEMPLATE_PRODUCT_TEST_CASE ("Subtraction of mixed or SIMD-unsupported element types", "[VCTR][Expressions][subtract]", (VCTR_ALL_EVALUATION_STRATEGIES), (VCTR_ELEMENT_TYPE_PAIRS_WITHOUT_COMMON_SIMD_REGISTER))
{
    [[maybe_unused]] constexpr auto& filter = TestType::filter;
    const auto [a, b] = TestType::ElementType::sources();

    const vctr::Vector filtered = filter << (a - b);
    const vctr::Vector unfiltered = a - b;

    // operator[] must not leak the promoted int of 8 and 16 bit sources, filters would narrow it implicitly then
    static_assert (std::same_as<decltype ((a - b)[0]), vctr::ValueType<decltype (a - b)>>);

    // The expression keeps the element type, while the reference below is subject to integer promotion
    using Result = vctr::ValueType<decltype (filtered)>;

    for (size_t i = 0; i < a.size(); ++i)
    {
        REQUIRE (filtered[i] == Result (a[i] - b[i]));
        REQUIRE (unfiltered[i] == Result (a[i] - b[i]));
    }
}

TEMPLATE_TEST_CASE ("SplitComplex subtraction", "[VCTR][Expressions][SplitComplex][subtract]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    SECTION ("Vector minus vector")
    {
        const vctr::SplitComplexVector<TestType> difference = splitA - splitB;
        REQUIRE_THAT (interleaved (difference), vctr::EqualsTransformedBy<subtraction> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));
    }

    SECTION ("Vector minus complex scalar")
    {
        const auto complexScalar = Complex (TestType (1.5), TestType (-2));
        const vctr::SplitComplexVector<TestType> difference = splitA - complexScalar;
        REQUIRE_THAT (interleaved (difference), vctr::EqualsTransformedBy<subtraction> (srcA, complexScalar).withEpsilon().withMargin (margin<TestType>));
    }
}
