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
T getPowerSpectrum (std::complex<T> src) { return src.real() * src.real() + src.imag() * src.imag(); }

TEMPLATE_PRODUCT_TEST_CASE ("PowerSpectrum", "[VCTR][Expressions][Complex][powerSpectrum]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const vctr::Vector powerSpectrum = filter << vctr::powerSpectrum << srcA;
    const vctr::Vector powerSpectrumU = filter << vctr::powerSpectrum << srcUnaligned;

    // std::is_arithmetic is not true for complex values, so this checks if the return type is always real valued, even for
    // complex input
    static_assert (std::is_arithmetic_v<typename decltype (powerSpectrum)::value_type>);
    static_assert (std::is_arithmetic_v<typename decltype (powerSpectrumU)::value_type>);

    REQUIRE_THAT (powerSpectrum, vctr::EqualsTransformedBy<getPowerSpectrum> (srcA).withEpsilon (0.000001));
    REQUIRE_THAT (powerSpectrumU, vctr::EqualsTransformedBy<getPowerSpectrum> (srcUnaligned).withEpsilon (0.000001));
}

TEMPLATE_TEST_CASE ("SplitComplex powerSpectrum", "[VCTR][Expressions][SplitComplex][powerSpectrum]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    // Split-complex sources result in a real valued expression
    const vctr::Vector<TestType> ofContainer = vctr::powerSpectrum << splitA;
    const vctr::Vector<TestType> expectedOfContainer (srcA.size(), [&] (size_t i) { return std::norm (srcA[i]); });
    REQUIRE_THAT (ofContainer, vctr::Equals (expectedOfContainer).withEpsilon (vctr::detail::defaultEpsilon<TestType>));

    const vctr::Vector<TestType> ofExpression = vctr::powerSpectrum << (splitA * splitB);
    const vctr::Vector<TestType> expectedOfExpression (srcA.size(), [&] (size_t i) { return std::norm (srcA[i] * srcB[i]); });
    REQUIRE_THAT (ofExpression, vctr::Equals (expectedOfExpression).withEpsilon (vctr::detail::defaultEpsilon<TestType>));

    // Real valued expressions can be chained after it
    const vctr::Vector<TestType> sqrtOfPowerSpectrum = vctr::sqrt << vctr::powerSpectrum << splitA;
    const vctr::Vector<TestType> expectedMagnitude (srcA.size(), [&] (size_t i) { return std::abs (srcA[i]); });
    REQUIRE_THAT (sqrtOfPowerSpectrum, vctr::Equals (expectedMagnitude).withEpsilon (vctr::detail::defaultEpsilon<TestType>));
}
