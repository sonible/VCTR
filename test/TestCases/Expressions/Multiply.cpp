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
T multiplication (T a, T b) { return a * b; }

template <std::floating_point T>
std::complex<T> multiplicationWithConjugate (std::complex<T> a, std::complex<T> b) { return a * std::conj (b); }

TEMPLATE_PRODUCT_TEST_CASE ("Multiply", "[VCTR][Expressions][multiply]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, uint32_t, int64_t, uint64_t, std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const auto c = srcC[0];

    const vctr::Vector product1 = filter << (c * srcA);
    const vctr::Vector product2 = filter << (srcA * c);
    const vctr::Vector product3 = filter << (srcA * srcB);
    const vctr::Vector product4 = filter << vctr::multiplyByConstant<-2> << srcA;

    REQUIRE_THAT (product1, vctr::EqualsTransformedBy<multiplication> (srcA, c).withEpsilon());
    REQUIRE_THAT (product2, vctr::EqualsTransformedBy<multiplication> (srcA, c).withEpsilon());
    REQUIRE_THAT (product3, vctr::EqualsTransformedBy<multiplication> (srcA, srcB).withEpsilon());
    REQUIRE_THAT (product4, vctr::EqualsTransformedBy<multiplication> (srcA, ElementType (-2)).withEpsilon());

    // The vector sources below are expressions themselves, so their SIMD prepare functions get inlined into this one
    const vctr::Vector product5 = filter << (c * (srcA + srcB));
    const vctr::Vector product6 = filter << vctr::multiplyByConstant<-2> << (srcA + srcB);

    REQUIRE_THAT (product5, vctr::EqualsMappedBy ([&] (ElementType a, ElementType b) { return ElementType (c * (a + b)); }, srcA, srcB).withEpsilon());
    REQUIRE_THAT (product6, vctr::EqualsMappedBy ([] (ElementType a, ElementType b) { return ElementType ((a + b) * ElementType (-2)); }, srcA, srcB).withEpsilon());
}

TEMPLATE_PRODUCT_TEST_CASE ("Multiply in place", "[VCTR][Expressions][multiply]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, uint32_t, int64_t, uint64_t, std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const auto c = srcC[0];

    auto product1 = srcA;
    auto product2 = srcA;

    product1 *= srcB;
    product2 *= c;

    REQUIRE_THAT (product1, vctr::EqualsTransformedBy<multiplication> (srcA, srcB).withEpsilon());
    REQUIRE_THAT (product2, vctr::EqualsTransformedBy<multiplication> (srcA, c).withEpsilon());
}

TEMPLATE_PRODUCT_TEST_CASE ("Multiply 8 and 16 bit integers", "[VCTR][Expressions][multiply]", (VCTR_ALL_EVALUATION_STRATEGIES), (int8_t, uint8_t, int16_t, uint16_t))
{
    using ElementType = typename TestType::ElementType;
    [[maybe_unused]] constexpr auto& filter = TestType::filter;

    const vctr::Vector<ElementType> a { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
    const vctr::Vector<ElementType> b { 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };

    // operator[] must not leak the promoted int, filters would narrow it implicitly then
    static_assert (std::same_as<decltype ((a * b)[0]), ElementType>);

    const vctr::Vector product = filter << (a * b);
    REQUIRE_THAT (product, vctr::EqualsMappedBy ([] (ElementType x, ElementType y) { return ElementType (x * y); }, a, b));
}

TEMPLATE_TEST_CASE ("SplitComplex multiplication", "[VCTR][Expressions][SplitComplex][multiply]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    SECTION ("Vector times vector")
    {
        const vctr::SplitComplexVector<TestType> product = splitA * splitB;
        REQUIRE_THAT (interleaved (product), vctr::EqualsTransformedBy<multiplication> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));
    }

    SECTION ("Vector times real scalar")
    {
        const auto realScalar = TestType (-2.5);
        const vctr::SplitComplexVector<TestType> scaledByReal = splitA * realScalar;
        REQUIRE_THAT (interleaved (scaledByReal), vctr::EqualsTransformedBy<multiplication> (srcA, Complex (realScalar)).withEpsilon().withMargin (margin<TestType>));
    }

    SECTION ("Vector times complex scalar")
    {
        const auto complexScalar = Complex (TestType (1.5), TestType (-2));
        const vctr::SplitComplexVector<TestType> scaledByComplex = splitA * complexScalar;
        REQUIRE_THAT (interleaved (scaledByComplex), vctr::EqualsTransformedBy<multiplication> (srcA, complexScalar).withEpsilon().withMargin (margin<TestType>));
    }
}

TEMPLATE_TEST_CASE ("SplitComplex multiplication with less elements than a SIMD register", "[VCTR][Expressions][SplitComplex][multiply]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (3)

    const vctr::SplitComplexVector<TestType> product = splitA * splitB;

    REQUIRE_THAT (interleaved (product), vctr::EqualsTransformedBy<multiplication> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));
}

TEMPLATE_TEST_CASE ("SplitComplex multiplyConjugate", "[VCTR][Expressions][SplitComplex][multiplyConjugate]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    const vctr::SplitComplexVector<TestType> conjProd = vctr::multiplyConjugate (splitA, splitB);

    REQUIRE_THAT (interleaved (conjProd), vctr::EqualsTransformedBy<multiplicationWithConjugate> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));
}
