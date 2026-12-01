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

/** Returns 17 values whose sequential sum stays in range and ends at 34, so the mean is 2. With 2, 4 or 8 SIMD lanes,
    the first lane accumulates max and 1 and the second one -max and -1, so both wrap around to the minimum. Adding them
    up as signed values would overflow.
 */
template <class T>
vctr::Vector<T> cancellingValuesWithOverflowingLanes()
{
    constexpr auto max = std::numeric_limits<T>::max();

    vctr::Vector<T> v (17, T (0));
    v[0] = max;
    v[1] = -max;
    v[8] = T (1);
    v[9] = T (-1);
    v[16] = T (34);

    return v;
}

VCTR_START_IGNORE_WARNING_CLANG (implicit-const-int-float-conversion)

TEMPLATE_PRODUCT_TEST_CASE ("Mean", "[VCTR][Expressions][mean]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, std::complex<float>, std::complex<double>, int32_t, int64_t, uint32_t, uint64_t) )
{
    VCTR_TEST_DEFINES (10)

    const auto mean = vctr::mean << filter << srcA;
    const auto meanU = vctr::mean << filter << srcUnaligned;

    const auto meanMemFn = srcA.mean();
    const auto referenceMean = [] (const auto& src)
    {
        using Float = vctr::FloatType<vctr::RealType<ElementType>>;
        const auto sum = std::reduce (src.begin(), src.end());

        if constexpr (vctr::is::realNumber<ElementType>)
            return ElementType (Float (sum) / Float (src.size()));
        else
            return ElementType (sum / Float (src.size()));
    };

    const auto ref = referenceMean (srcA);
    const auto refU = referenceMean (srcUnaligned);

    const auto eps = vctr::RealType<ElementType> (0.001);

    if constexpr (vctr::is::complexFloatNumber<ElementType>)
    {
        REQUIRE_THAT (mean.real(), Catch::Matchers::WithinRel (meanMemFn.real(), eps));
        REQUIRE_THAT (mean.imag(), Catch::Matchers::WithinRel (meanMemFn.imag(), eps));
        REQUIRE_THAT (mean.real(), Catch::Matchers::WithinRel (ref.real(), eps));
        REQUIRE_THAT (mean.imag(), Catch::Matchers::WithinRel (ref.imag(), eps));
        REQUIRE_THAT (meanU.real(), Catch::Matchers::WithinRel (refU.real(), eps));
        REQUIRE_THAT (meanU.imag(), Catch::Matchers::WithinRel (refU.imag(), eps));
    }
    else if constexpr (vctr::is::realFloatNumber<ElementType>)
    {
        REQUIRE_THAT (mean, Catch::Matchers::WithinRel (meanMemFn, eps));
        REQUIRE_THAT (mean, Catch::Matchers::WithinRel (ref, eps));
        REQUIRE_THAT (meanU, Catch::Matchers::WithinRel (refU, eps));
    }
    else
    {
        REQUIRE (mean == meanMemFn);
        REQUIRE (mean == ref);
        REQUIRE (meanU == refU);
    }
}

TEMPLATE_PRODUCT_TEST_CASE ("MeanSquare", "[VCTR][Expressions][meanSquare]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, std::complex<float>, std::complex<double>, int32_t, int64_t, uint32_t, uint64_t) )
{
    VCTR_TEST_DEFINES (10)

    const auto meanSquare = vctr::meanSquare << filter << srcA;
    const auto meanSquareU = vctr::meanSquare << filter << srcUnaligned;

    vctr::Vector srcASquared = vctr::square << srcA;
    vctr::Vector srcUSquared = vctr::square << srcUnaligned;

    const auto meanSquareMemFn = srcA.meanSquare();
    const auto ref = std::reduce (srcASquared.begin(), srcASquared.end()) / ElementType (vctr::RealType<ElementType> (srcASquared.size()));
    const auto refU = std::reduce (srcUSquared.begin(), srcUSquared.end()) / ElementType (vctr::RealType<ElementType> (srcUSquared.size()));

    const auto eps = vctr::RealType<ElementType> (0.0001);

    if constexpr (vctr::is::complexFloatNumber<ElementType>)
    {
        REQUIRE_THAT (meanSquare.real(), Catch::Matchers::WithinRel (meanSquareMemFn.real(), eps));
        REQUIRE_THAT (meanSquare.imag(), Catch::Matchers::WithinRel (meanSquareMemFn.imag(), eps));
        REQUIRE_THAT (meanSquare.real(), Catch::Matchers::WithinRel (ref.real(), eps));
        REQUIRE_THAT (meanSquare.imag(), Catch::Matchers::WithinRel (ref.imag(), eps));
        REQUIRE_THAT (meanSquareU.real(), Catch::Matchers::WithinRel (refU.real(), eps));
        REQUIRE_THAT (meanSquareU.imag(), Catch::Matchers::WithinRel (refU.imag(), eps));
    }
    else if constexpr (vctr::is::realFloatNumber<ElementType>)
    {
        REQUIRE_THAT (meanSquare, Catch::Matchers::WithinRel (meanSquareMemFn, eps));
        REQUIRE_THAT (meanSquare, Catch::Matchers::WithinRel (ref, eps));
        REQUIRE_THAT (meanSquareU, Catch::Matchers::WithinRel (refU, eps));
    }
    else
    {
        REQUIRE (meanSquare == meanSquareMemFn);
        REQUIRE (meanSquare == ref);
        REQUIRE (meanSquareU == refU);
    }
}

TEMPLATE_PRODUCT_TEST_CASE ("RMS", "[VCTR][Expressions][rms]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const auto rms = vctr::rms << filter << srcA;
    const auto rmsU = vctr::rms << filter << srcUnaligned;

    vctr::Vector srcASquared = vctr::square << srcA;
    vctr::Vector srcUSquared = vctr::square << srcUnaligned;

    const auto rmsMemFn = srcA.rms();
    const auto ref = ElementType (std::sqrt (std::reduce (srcASquared.begin(), srcASquared.end()) / ElementType (vctr::RealType<ElementType> (srcASquared.size()))));
    const auto refU = ElementType (std::sqrt (std::reduce (srcUSquared.begin(), srcUSquared.end()) / ElementType (vctr::RealType<ElementType> (srcUSquared.size()))));

    const auto eps = vctr::RealType<ElementType> (0.00002);

    if constexpr (vctr::is::complexFloatNumber<ElementType>)
    {
        REQUIRE_THAT (rms.real(), Catch::Matchers::WithinRel (rmsMemFn.real(), eps));
        REQUIRE_THAT (rms.imag(), Catch::Matchers::WithinRel (rmsMemFn.imag(), eps));
        REQUIRE_THAT (rms.real(), Catch::Matchers::WithinRel (ref.real(), eps));
        REQUIRE_THAT (rms.imag(), Catch::Matchers::WithinRel (ref.imag(), eps));
        REQUIRE_THAT (rmsU.real(), Catch::Matchers::WithinRel (refU.real(), eps));
        REQUIRE_THAT (rmsU.imag(), Catch::Matchers::WithinRel (refU.imag(), eps));
    }
    else if constexpr (vctr::is::realFloatNumber<ElementType>)
    {
        REQUIRE_THAT (rms, Catch::Matchers::WithinRel (rmsMemFn, eps));
        REQUIRE_THAT (rms, Catch::Matchers::WithinRel (ref, eps));
        REQUIRE_THAT (rmsU, Catch::Matchers::WithinRel (refU, eps));
    }
    else
    {
        REQUIRE (rms == rmsMemFn);
        REQUIRE (rms == ref);
        REQUIRE (rmsU == refU);
    }
}

VCTR_END_IGNORE_WARNING_CLANG

TEMPLATE_PRODUCT_TEST_CASE ("Mean of signed integers whose SIMD lanes overflow", "[VCTR][Expressions][mean]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (int32_t, int64_t) )
{
    VCTR_TEST_DEFINES (17)

    const auto src = cancellingValuesWithOverflowingLanes<ElementType>();

    REQUIRE ((vctr::mean << filter << src) == ElementType (2));
}
