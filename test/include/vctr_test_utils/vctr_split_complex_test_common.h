/*
  ==============================================================================
    DO NOT ALTER OR REMOVE COPYRIGHT NOTICES OR THIS FILE HEADER.

    Copyright 2026- by sonible GmbH.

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

#pragma once

#include <vctr_test_utils/vctr_test_common.h>

//==============================================================================
/** The split complex math is evaluated with a different formula than std::complex uses, so the results may differ
    by some rounding errors. The margin covers the cases where the real or imaginary result is close to zero while
    the intermediate products are not.
 */
template <class T>
constexpr double margin = std::same_as<T, float> ? 1e-2 : 1e-9;

/** Returns the values of a split complex container as an interleaved std::complex Vector, so that it can be checked
    with the usual vctr matchers.
 */
template <class ContainerType>
auto interleaved (const vctr::SplitComplexBase<ContainerType>& splitComplex)
{
    using Complex = typename vctr::SplitComplexBase<ContainerType>::ComplexType;
    return vctr::Vector<Complex> (splitComplex.size(), [&] (size_t i) { return splitComplex.get (i); });
}

/** Checks that the real and imaginary parts of a split complex container approximately match the expected
    interleaved values.

    Used where the expected values are computed by a reference implementation that takes more than two sources, which
    EqualsTransformedBy doesn't support.
 */
template <class ContainerType, class Complex>
void requireApproxEqual (const vctr::SplitComplexBase<ContainerType>& actual, const vctr::Vector<Complex>& expected)
{
    using T = typename Complex::value_type;

    const vctr::SplitComplexVector<T> expectedSplit (expected);
    const vctr::Vector<T> expectedReal (expectedSplit.real());
    const vctr::Vector<T> expectedImag (expectedSplit.imag());

    REQUIRE (actual.size() == expected.size());
    REQUIRE_THAT (actual.real(), vctr::Equals (expectedReal).withEpsilon (vctr::detail::defaultEpsilon<T>).withMargin (margin<T>));
    REQUIRE_THAT (actual.imag(), vctr::Equals (expectedImag).withEpsilon (vctr::detail::defaultEpsilon<T>).withMargin (margin<T>));
}

/** Computes the expected values of an expression chain by applying fn to the interleaved sources element-wise. */
template <class Complex, class Fn>
vctr::Vector<Complex> expectedChainResult (const vctr::Vector<Complex>& a,
                                           const vctr::Vector<Complex>& b,
                                           const vctr::Vector<Complex>& c,
                                           const vctr::Vector<Complex>& d,
                                           Fn&& fn)
{
    return vctr::Vector<Complex> (a.size(), [&] (size_t i) { return fn (a[i], b[i], c[i], d[i]); });
}

/** Defines a few things needed in nearly every split complex test case:

    - Complex: The std::complex type matching the TestType
    - srcA, srcB, srcC, srcD: Four Vectors sized testVectorSize with random, nonzero interleaved complex values
    - splitA, splitB, splitC, splitD: Four SplitComplexVectors holding the same values as srcA to srcD
 */
#define VCTR_SPLIT_COMPLEX_TEST_DEFINES(testVectorSize)                                                        \
    using Complex = std::complex<TestType>;                                                                    \
    [[maybe_unused]] const auto srcA = UnitTestValues<Complex>::template vector<testVectorSize, 0> (true);     \
    [[maybe_unused]] const auto srcB = UnitTestValues<Complex>::template vector<testVectorSize, 1> (true);     \
    [[maybe_unused]] const auto srcC = UnitTestValues<Complex>::template vector<testVectorSize, 2> (true);     \
    [[maybe_unused]] const auto srcD = UnitTestValues<Complex>::template vector<testVectorSize, 3> (true);     \
    [[maybe_unused]] const vctr::SplitComplexVector<TestType> splitA (srcA);                                   \
    [[maybe_unused]] const vctr::SplitComplexVector<TestType> splitB (srcB);                                   \
    [[maybe_unused]] const vctr::SplitComplexVector<TestType> splitC (srcC);                                   \
    [[maybe_unused]] const vctr::SplitComplexVector<TestType> splitD (srcD);
