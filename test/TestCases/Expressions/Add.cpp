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
T addition (T a, T b) { return a + b; }

TEMPLATE_PRODUCT_TEST_CASE ("Addition", "[VCTR][Expressions][add]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, uint32_t, int64_t, uint64_t, std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const auto c = srcC[0];

    const vctr::Vector sum1 = filter << (c + srcA);
    const vctr::Vector sum2 = filter << (srcA + c);
    const vctr::Vector sum3 = filter << (srcA + srcB);
    const vctr::Vector sum4 = filter << vctr::addConstant<42> << srcA;

    REQUIRE_THAT (sum1, vctr::EqualsTransformedBy<addition> (srcA, c));
    REQUIRE_THAT (sum2, vctr::EqualsTransformedBy<addition> (srcA, c));
    REQUIRE_THAT (sum3, vctr::EqualsTransformedBy<addition> (srcA, srcB));
    REQUIRE_THAT (sum4, vctr::EqualsTransformedBy<addition> (srcA, ElementType (42)));

    // The vector sources below are expressions themselves, so their SIMD prepare functions get inlined into this one
    const vctr::Vector sum5 = filter << (c + (srcA + srcB));
    const vctr::Vector sum6 = filter << vctr::addConstant<42> << (srcA + srcB);

    REQUIRE_THAT (sum5, vctr::EqualsMappedBy ([&] (ElementType a, ElementType b) { return ElementType (c + (a + b)); }, srcA, srcB));
    REQUIRE_THAT (sum6, vctr::EqualsMappedBy ([] (ElementType a, ElementType b) { return ElementType ((a + b) + ElementType (42)); }, srcA, srcB));
}

TEMPLATE_PRODUCT_TEST_CASE ("Addition in place", "[VCTR][Expressions][add]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, uint32_t, int64_t, uint64_t, std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const auto c = srcC[0];

    auto sum1 = srcA;
    auto sum2 = srcA;

    sum1 += srcB;
    sum2 += c;

    REQUIRE_THAT (sum1, vctr::EqualsTransformedBy<addition> (srcA, srcB).withEpsilon());
    REQUIRE_THAT (sum2, vctr::EqualsTransformedBy<addition> (srcA, c).withEpsilon());

    // Operator += implements special accelerated handling for the case of multiply-accumulate operations
    auto mac1 = srcA;
    auto mac2 = srcA;
    //auto mac3 = srcA;

    mac1 += srcB * srcC;
    mac2 += srcB * c;
    // Todo: This causes build errors on some platforms. https://github.com/sonible/VCTR/issues/70
    //mac3 += vctr::multiplyByConstant<42> << srcB;

    const auto eps = vctr::RealType<ElementType> (0.0001);

    for (size_t i = 0; i < 10; ++i)
    {
        if constexpr (vctr::is::complexFloatNumber<ElementType>)
        {
            REQUIRE_THAT (mac1[i].real(), Catch::Matchers::WithinRel ((srcA[i] + srcB[i] * srcC[i]).real(), eps));
            REQUIRE_THAT (mac1[i].imag(), Catch::Matchers::WithinRel ((srcA[i] + srcB[i] * srcC[i]).imag(), eps));
            REQUIRE_THAT (mac2[i].real(), Catch::Matchers::WithinRel ((srcA[i] + srcB[i] * c).real(), eps));
            REQUIRE_THAT (mac2[i].imag(), Catch::Matchers::WithinRel ((srcA[i] + srcB[i] * c).imag(), eps));
        }
        else if constexpr (vctr::is::realFloatNumber<ElementType>)
        {
            REQUIRE_THAT (mac1[i], Catch::Matchers::WithinRel (srcA[i] + srcB[i] * srcC[i], eps));
            REQUIRE_THAT (mac2[i], Catch::Matchers::WithinRel (srcA[i] + srcB[i] * c, eps));
        }
        else
        {
            REQUIRE (mac1[i] == srcA[i] + srcB[i] * srcC[i]);
            REQUIRE (mac2[i] == srcA[i] + srcB[i] * c);
        }
    }
}

TEMPLATE_PRODUCT_TEST_CASE ("Addition of mixed or SIMD-unsupported element types", "[VCTR][Expressions][add]", (VCTR_ALL_EVALUATION_STRATEGIES), (VCTR_ELEMENT_TYPE_PAIRS_WITHOUT_COMMON_SIMD_REGISTER))
{
    [[maybe_unused]] constexpr auto& filter = TestType::filter;
    const auto [a, b] = TestType::ElementType::sources();

    const vctr::Vector filtered = filter << (a + b);
    const vctr::Vector unfiltered = a + b;

    // operator[] must not leak the promoted int of 8 and 16 bit sources, filters would narrow it implicitly then
    static_assert (std::same_as<decltype ((a + b)[0]), vctr::ValueType<decltype (a + b)>>);

    // The expression keeps the element type, while the reference below is subject to integer promotion
    using Result = vctr::ValueType<decltype (filtered)>;

    for (size_t i = 0; i < a.size(); ++i)
    {
        REQUIRE (filtered[i] == Result (a[i] + b[i]));
        REQUIRE (unfiltered[i] == Result (a[i] + b[i]));
    }
}

TEMPLATE_TEST_CASE ("SplitComplex addition", "[VCTR][Expressions][SplitComplex][add]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    SECTION ("Vector plus vector")
    {
        const vctr::SplitComplexVector<TestType> sum = splitA + splitB;
        REQUIRE_THAT (interleaved (sum), vctr::EqualsTransformedBy<addition> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));
    }

    SECTION ("Vector plus complex scalar")
    {
        const auto complexScalar = Complex (TestType (1.5), TestType (-2));
        const vctr::SplitComplexVector<TestType> sum = splitA + complexScalar;
        REQUIRE_THAT (interleaved (sum), vctr::EqualsTransformedBy<addition> (srcA, complexScalar).withEpsilon().withMargin (margin<TestType>));
    }
}
