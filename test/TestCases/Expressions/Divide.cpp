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

#if VCTR_MSVC
// MSVC emits warnings about instanciations of division<std::complex<uint32_t>> - which is probably a false warning
// generated during overload resolution for vctr::EqualsTransformedBy
#pragma warning(disable : 4146)
#endif

namespace test::divide
{
template <vctr::is::complexFloatNumber T>
static constexpr auto getEpsilon()
{
    return 1e-4; // larger tolerance because of larger rounding errors (e.g., because components are affected by cancellation)
}

template <class T>
static constexpr auto getEpsilon()
requires (! vctr::is::complexFloatNumber<T>)
{
    return std::numeric_limits<T>::epsilon() * 100.0;
}

TEMPLATE_PRODUCT_TEST_CASE ("Division", "[VCTR][Expressions][divide]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, uint32_t, int64_t, uint64_t, std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES_NO_ZEROS (10)

    auto division = [] (ElementType a, ElementType b) { return a / b; };

    const auto c = srcC[0];

    // clang-format off
    const vctr::Vector constantDividedByVec = filter << (c / srcA);
    const vctr::Vector vecDividedByConstant = filter << (srcA / c);
    const vctr::Vector vecDividedByVec      = filter << (srcA / srcB);

    REQUIRE_THAT (constantDividedByVec, vctr::EqualsTransformedBy<division> (c, srcA).withEpsilon(getEpsilon<ElementType>()));
    REQUIRE_THAT (vecDividedByConstant, vctr::EqualsTransformedBy<division> (srcA, c).withEpsilon(getEpsilon<ElementType>()));
    REQUIRE_THAT (vecDividedByVec,      vctr::EqualsTransformedBy<division> (srcA, srcB).withEpsilon(getEpsilon<ElementType>()));
    // clang-format on
}

TEMPLATE_PRODUCT_TEST_CASE ("Divide in place", "[VCTR][divide]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, uint32_t, int64_t, uint64_t, std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES_NO_ZEROS (10)

    auto division = [] (ElementType a, ElementType b) { return a / b; };

    const auto c = srcC[0];

    auto quotient1 = srcA;
    auto quotient2 = srcA;

    quotient1 /= srcB;
    quotient2 /= c;

    REQUIRE_THAT (quotient1, vctr::EqualsTransformedBy<division> (srcA, srcB).withEpsilon (getEpsilon<ElementType>()));
    REQUIRE_THAT (quotient2, vctr::EqualsTransformedBy<division> (srcA, c).withEpsilon (getEpsilon<ElementType>()));
}

TEMPLATE_PRODUCT_TEST_CASE ("Division of mixed or SIMD-unsupported element types", "[VCTR][Expressions][divide]", (VCTR_ALL_EVALUATION_STRATEGIES), (VCTR_ELEMENT_TYPE_PAIRS_WITHOUT_COMMON_SIMD_REGISTER))
{
    [[maybe_unused]] constexpr auto& filter = TestType::filter;
    const auto [a, b] = TestType::ElementType::sources();

    const vctr::Vector filtered = filter << (a / b);
    const vctr::Vector unfiltered = a / b;

    // The expression keeps the element type, while the reference below is subject to integer promotion
    using Result = vctr::ValueType<decltype (filtered)>;

    for (size_t i = 0; i < a.size(); ++i)
    {
        REQUIRE (filtered[i] == Result (a[i] / b[i]));
        REQUIRE (unfiltered[i] == Result (a[i] / b[i]));
    }
}

TEMPLATE_TEST_CASE ("SplitComplex division", "[VCTR][Expressions][SplitComplex][divide]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    auto division = [] (Complex a, Complex b) { return a / b; };

    SECTION ("Vector divided by vector")
    {
        const vctr::SplitComplexVector<TestType> quotient = splitA / splitB;
        REQUIRE_THAT (interleaved (quotient), vctr::EqualsTransformedBy<division> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));
    }

    SECTION ("Vector divided by real scalar")
    {
        const auto realScalar = TestType (-2.5);
        const vctr::SplitComplexVector<TestType> quotient = splitA / realScalar;
        REQUIRE_THAT (interleaved (quotient), vctr::EqualsTransformedBy<division> (srcA, Complex (realScalar)).withEpsilon().withMargin (margin<TestType>));
    }

    SECTION ("Vector divided by complex scalar")
    {
        const auto complexScalar = Complex (TestType (1.5), TestType (-2));
        const vctr::SplitComplexVector<TestType> quotient = splitA / complexScalar;
        REQUIRE_THAT (interleaved (quotient), vctr::EqualsTransformedBy<division> (srcA, complexScalar).withEpsilon().withMargin (margin<TestType>));
    }
}

TEMPLATE_TEST_CASE ("SplitComplex division by small values", "[VCTR][Expressions][SplitComplex][divide]", float, double)
{
    using Complex = std::complex<TestType>;

    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    constexpr size_t size = 101;

    // The squared magnitude of a value with parts of this size is a subnormal number whose reciprocal overflows
    constexpr auto smallParts = std::same_as<TestType, float> ? TestType (1e-20) : TestType (1e-160);

    // A subnormal number whose reciprocal overflows
    constexpr auto subnormal = std::same_as<TestType, float> ? TestType (1e-39) : TestType (1e-310);

    // A normal number whose square underflows to zero
    constexpr auto tiny = std::same_as<TestType, float> ? TestType (1e-30) : TestType (1e-200);

    const auto filled = [&] (Complex value)
    {
        vctr::SplitComplexVector<TestType> v (size);
        v.fill (value);
        return v;
    };

    const vctr::Vector<Complex> expected (size, Complex (1, 1));

    SECTION ("Vector divided by vector")
    {
        const vctr::SplitComplexVector<TestType> quotient = filled ({ smallParts, smallParts }) / filled ({ smallParts, 0 });
        REQUIRE_THAT (interleaved (quotient), vctr::Equals (expected).withEpsilon (vctr::detail::defaultEpsilon<TestType>));
    }

    SECTION ("Vector divided by real scalar")
    {
        const vctr::SplitComplexVector<TestType> quotient = filled ({ subnormal, subnormal }) / subnormal;
        REQUIRE_THAT (interleaved (quotient), vctr::Equals (expected).withEpsilon (vctr::detail::defaultEpsilon<TestType>));
    }

    SECTION ("Vector divided by tiny complex scalar")
    {
        const vctr::SplitComplexVector<TestType> realDivisor = filled ({ tiny, tiny }) / Complex (tiny, 0);
        REQUIRE_THAT (interleaved (realDivisor), vctr::Equals (expected).withEpsilon (vctr::detail::defaultEpsilon<TestType>));

        const vctr::SplitComplexVector<TestType> imagDivisor = filled ({ -tiny, tiny }) / Complex (0, tiny);
        REQUIRE_THAT (interleaved (imagDivisor), vctr::Equals (expected).withEpsilon (vctr::detail::defaultEpsilon<TestType>));

        // 2i * tiny / ((1 + i) * tiny) = 1 + i
        const vctr::SplitComplexVector<TestType> complexDivisor = filled ({ 0, 2 * tiny }) / Complex (tiny, tiny);
        REQUIRE_THAT (interleaved (complexDivisor), vctr::Equals (expected).withEpsilon (vctr::detail::defaultEpsilon<TestType>));
    }
}
} // namespace test::divide
