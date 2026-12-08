/*
  ==============================================================================
    DO NOT ALTER OR REMOVE COPYRIGHT NOTICES OR THIS FILE HEADER.

    Copyright 2023 by sonible GmbH.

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

template <std::floating_point T>
std::complex<T> conjugate (std::complex<T> v) { return std::conj (v); }

TEMPLATE_PRODUCT_TEST_CASE ("Conjugate", "[VCTR][Expressions][Complex][conj]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const vctr::Vector conj = filter << vctr::conjugate << srcA;
    const vctr::Vector conjU = filter << vctr::conjugate << srcUnaligned;

    REQUIRE_THAT (conj, vctr::EqualsTransformedBy<conjugate> (srcA));
    REQUIRE_THAT (conjU, vctr::EqualsTransformedBy<conjugate> (srcUnaligned));
}

TEMPLATE_TEST_CASE ("SplitComplex conjugate", "[VCTR][Expressions][SplitComplex][conj]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    const vctr::SplitComplexVector<TestType> conjOfContainer = vctr::conjugate << splitA;
    REQUIRE_THAT (interleaved (conjOfContainer), vctr::EqualsTransformedBy<conjugate> (srcA));

    const vctr::SplitComplexVector<TestType> conjOfExpression = vctr::conjugate << (splitA * splitB);
    requireApproxEqual (conjOfExpression, expectedChainResult (srcA, srcB, srcC, srcD, [] (auto a, auto b, auto, auto) { return std::conj (a * b); }));

    // Chained builders
    const vctr::SplitComplexVector<TestType> twice = vctr::conjugate << vctr::conjugate << splitA;
    REQUIRE_THAT (interleaved (twice), vctr::Equals (srcA));
}
