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
    EqualsTransformedBy doesn't support. Pass a larger absoluteMargin where the rounding errors can be larger than the
    default margin, see requireChainResult.
 */
template <class ContainerType, class Complex>
void requireApproxEqual (const vctr::SplitComplexBase<ContainerType>& actual,
                         const vctr::Vector<Complex>& expected,
                         double absoluteMargin = margin<typename Complex::value_type>)
{
    using T = typename Complex::value_type;

    const vctr::SplitComplexVector<T> expectedSplit (expected);
    const vctr::Vector<T> expectedReal (expectedSplit.real());
    const vctr::Vector<T> expectedImag (expectedSplit.imag());

    REQUIRE (actual.size() == expected.size());
    REQUIRE_THAT (actual.real(), vctr::Equals (expectedReal).withEpsilon (vctr::detail::defaultEpsilon<T>).withMargin (absoluteMargin));
    REQUIRE_THAT (actual.imag(), vctr::Equals (expectedImag).withEpsilon (vctr::detail::defaultEpsilon<T>).withMargin (absoluteMargin));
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

//==============================================================================
/** An upper bound of the magnitude of a value in an expression chain.

    Evaluating an expression chain with MagnitudeBound operands instead of complex values gives an upper bound of the
    magnitudes of all its intermediate results, because + and - add the magnitudes of their operands, * multiplies and
    / divides them. The rounding errors of the chain grow with these magnitudes rather than with the magnitude of its
    result, which can be much smaller when large terms cancel each other.
 */
struct MagnitudeBound
{
    double value;
};

/** Returns the MagnitudeBound of a real or complex value, or the bound itself. */
template <class T>
MagnitudeBound toMagnitudeBound (T x)
{
    if constexpr (std::same_as<T, MagnitudeBound>)
        return x;
    else
        return { double (std::abs (x)) };
}

template <class A, class B>
concept hasMagnitudeBoundOperand = std::same_as<A, MagnitudeBound> || std::same_as<B, MagnitudeBound>;

// clang-format off
template <class A, class B> requires hasMagnitudeBoundOperand<A, B>
MagnitudeBound operator+ (A a, B b) { return { toMagnitudeBound (a).value + toMagnitudeBound (b).value }; }

template <class A, class B> requires hasMagnitudeBoundOperand<A, B>
MagnitudeBound operator- (A a, B b) { return { toMagnitudeBound (a).value + toMagnitudeBound (b).value }; }

template <class A, class B> requires hasMagnitudeBoundOperand<A, B>
MagnitudeBound operator* (A a, B b) { return { toMagnitudeBound (a).value * toMagnitudeBound (b).value }; }

template <class A, class B> requires hasMagnitudeBoundOperand<A, B>
MagnitudeBound operator/ (A a, B b) { return { toMagnitudeBound (a).value / toMagnitudeBound (b).value }; }
// clang-format on

/** std::conj for reference implementations of expression chains, which also accepts a MagnitudeBound. */
template <class T>
T conjugateOf (T x)
{
    if constexpr (std::same_as<T, MagnitudeBound>)
        return x;
    else
        return std::conj (x);
}

/** Checks the result of an expression chain against the reference implementation fn, applied to the interleaved
    sources element-wise.

    The absolute margin is scaled by the largest MagnitudeBound of the chain, so that the rounding errors of both
    the expression and the reference stay within it even when the terms of an element cancel each other. Use
    conjugateOf instead of std::conj in fn.
 */
template <class ContainerType, class Complex, class Fn>
void requireChainResult (const vctr::SplitComplexBase<ContainerType>& actual,
                         const vctr::Vector<Complex>& a,
                         const vctr::Vector<Complex>& b,
                         const vctr::Vector<Complex>& c,
                         const vctr::Vector<Complex>& d,
                         Fn&& fn)
{
    using T = typename Complex::value_type;

    double maxMagnitude = 0.0;

    for (size_t i = 0; i < a.size(); ++i)
    {
        const auto bound = fn (toMagnitudeBound (a[i]), toMagnitudeBound (b[i]), toMagnitudeBound (c[i]), toMagnitudeBound (d[i]));
        maxMagnitude = std::max (maxMagnitude, bound.value);
    }

    // A few rounding errors per operation, for the expression and for the reference
    const auto roundingErrorMargin = 16.0 * double (std::numeric_limits<T>::epsilon()) * maxMagnitude;

    requireApproxEqual (actual, expectedChainResult (a, b, c, d, fn), std::max (margin<T>, roundingErrorMargin));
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
