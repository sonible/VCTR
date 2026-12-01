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

#include <catch2/benchmark/catch_benchmark.hpp>
#include <vctr_test_utils/vctr_test_common.h>

// clang-format off
template <vctr::is::realFloatNumber T> auto magToDbFS    (T x) { return std::max (std::log10 (x) * T (20), T (-100)); }
template <vctr::is::realFloatNumber T> auto magToDbPower (T x) { return std::max (std::log10 (x) * T (10), T (-100)); }
// clang-format on

TEMPLATE_PRODUCT_TEST_CASE ("Decibels", "[VCTR][Expressions][Decibels]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double) )
{
    VCTR_TEST_DEFINES_WITH_TRAILING_ZERO_IN_RANGE (0, 2, 10)

    // clang-format off

    const vctr::Vector dBFS     = filter << vctr::magToDb<vctr::dBFS> << srcD;
    const vctr::Vector dBFSU    = filter << vctr::magToDb<vctr::dBFS> << srcUnaligned;
    const vctr::Vector dBPower  = filter << vctr::magToDb<vctr::dBPower> << srcD;
    const vctr::Vector dBPowerU = filter << vctr::magToDb<vctr::dBPower> << srcUnaligned;

    REQUIRE_THAT (dBFS,     vctr::EqualsTransformedBy<magToDbFS> (srcD).withEpsilon (0.000001));
    REQUIRE_THAT (dBFSU,    vctr::EqualsTransformedBy<magToDbFS> (srcUnaligned).withEpsilon (0.000001));
    REQUIRE_THAT (dBPower,  vctr::EqualsTransformedBy<magToDbPower> (srcD).withEpsilon (0.000001));
    REQUIRE_THAT (dBPowerU, vctr::EqualsTransformedBy<magToDbPower> (srcUnaligned).withEpsilon (0.000001));

    // The last source element is a magnitude of 0. This should result in the default minimum dB value which is -100
    REQUIRE (dBFS[9]     == ElementType (-100));
    REQUIRE (dBFSU[8]    == ElementType (-100));
    REQUIRE (dBPower[9]  == ElementType (-100));
    REQUIRE (dBPowerU[8] == ElementType (-100));

    // Transforming back to linear values should result in the original values
    const vctr::Vector magFS     = filter << vctr::dbToMag<vctr::dBFS> << dBFS;
    const vctr::Vector magFSU    = filter << vctr::dbToMag<vctr::dBFS> << dBFS.template subSpan<1>();
    const vctr::Vector magPower  = filter << vctr::dbToMag<vctr::dBPower> << dBPower;
    const vctr::Vector magPowerU = filter << vctr::dbToMag<vctr::dBPower> << dBPower.template subSpan<1>();

    // The zero magnitude was clamped to -100 dB, which transforms back to 1e-5 for dBFS and 1e-10 for dBPower. The margin
    // must be a bit larger than that, since the result can be rounded above 1e-5 (e.g. by vForce pow on Apple).
    REQUIRE_THAT (magFS,     vctr::Equals (srcD).withMargin (0.000011));
    REQUIRE_THAT (magFSU,    vctr::Equals (srcUnaligned).withMargin (0.000011));
    REQUIRE_THAT (magPower,  vctr::Equals (srcD).withMargin (0.000011));
    REQUIRE_THAT (magPowerU, vctr::Equals (srcUnaligned).withMargin (0.000011));

    // clang-format on
}

TEMPLATE_PRODUCT_TEST_CASE ("Fast decibel approximations", "[VCTR][Expressions][Decibels]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float) )
{
    VCTR_TEST_DEFINES_WITH_TRAILING_ZERO_IN_RANGE (0, 2, 10)

    // fastLog2 has a maximum absolute error of about 1.5e-4 over the entire float range. Scaled by 20 / log2 (10)
    // this results in a maximum absolute error of about 0.0009 dB for dBFS and half of it for dBPower. Since the
    // error is absolute, a relative tolerance does not work for magnitudes close to 1, where the expected dB values
    // approach 0.
    constexpr double dbMargin = 0.001;

    // Going back from dB to magnitude through fastExp2, the roundtrip has a maximum relative error of about 1.5e-4.
    // The absolute margin covers a magnitude of 0, which comes back as the magnitude of the -100 dB floor (1e-5 for
    // dBFS).
    constexpr double magEpsilon = 0.0002;
    constexpr double magMargin  = 0.00002;

    // Magnitudes close to 1 and the magnitudes with the largest absolute fastLog2 error in dBFS and dBPower range
    const vctr::Vector<ElementType> nearUnit { 0.999539912f, 0.99999994f, 1.0f, 1.00000012f, 0.9999f, 1.0001f, 0.999f, 1.001f,
                                               0.99f, 1.01f, 0.5f, 2.0f, 1.5f, 0.25f, 1.38542673e-05f, 2.10123918e-10f };

    // clang-format off
    const vctr::Vector dBFS      = filter << vctr::fastMagToDb<vctr::dBFS> << srcD;
    const vctr::Vector dBFSU     = filter << vctr::fastMagToDb<vctr::dBFS> << srcUnaligned;
    const vctr::Vector dBFSN     = filter << vctr::fastMagToDb<vctr::dBFS> << nearUnit;
    const vctr::Vector dBPower   = filter << vctr::fastMagToDb<vctr::dBPower> << srcD;
    const vctr::Vector dBPowerU  = filter << vctr::fastMagToDb<vctr::dBPower> << srcUnaligned;
    const vctr::Vector dBPowerN  = filter << vctr::fastMagToDb<vctr::dBPower> << nearUnit;

    REQUIRE_THAT (dBFS,     vctr::EqualsTransformedBy<magToDbFS> (srcD).withMargin (dbMargin));
    REQUIRE_THAT (dBFSU,    vctr::EqualsTransformedBy<magToDbFS> (srcUnaligned).withMargin (dbMargin));
    REQUIRE_THAT (dBFSN,    vctr::EqualsTransformedBy<magToDbFS> (nearUnit).withMargin (dbMargin));
    REQUIRE_THAT (dBPower,  vctr::EqualsTransformedBy<magToDbPower> (srcD).withMargin (dbMargin));
    REQUIRE_THAT (dBPowerU, vctr::EqualsTransformedBy<magToDbPower> (srcUnaligned).withMargin (dbMargin));
    REQUIRE_THAT (dBPowerN, vctr::EqualsTransformedBy<magToDbPower> (nearUnit).withMargin (dbMargin));

    // The last source element is a magnitude of 0. This should result in the default minimum dB value which is -100
    REQUIRE (dBFS[9]     == ElementType (-100));
    REQUIRE (dBFSU[8]    == ElementType (-100));
    REQUIRE (dBPower[9]  == ElementType (-100));
    REQUIRE (dBPowerU[8] == ElementType (-100));

    // Transforming back to linear values should result in the original values
    const vctr::Vector magFS     = filter << vctr::fastDbToMag<vctr::dBFS> << dBFS;
    const vctr::Vector magFSU    = filter << vctr::fastDbToMag<vctr::dBFS> << dBFS.template subSpan<1>();
    const vctr::Vector magPower  = filter << vctr::fastDbToMag<vctr::dBPower> << dBPower;
    const vctr::Vector magPowerU = filter << vctr::fastDbToMag<vctr::dBPower> << dBPower.template subSpan<1>();
    const vctr::Vector magPowerN = filter << vctr::fastDbToMag<vctr::dBPower> << dBPowerN;

    REQUIRE_THAT (magFS,     vctr::Equals (srcD).withMargin (magMargin).withEpsilon (magEpsilon));
    REQUIRE_THAT (magFSU,    vctr::Equals (srcUnaligned).withMargin (magMargin).withEpsilon (magEpsilon));
    REQUIRE_THAT (magPower,  vctr::Equals (srcD).withMargin (magMargin).withEpsilon (magEpsilon));
    REQUIRE_THAT (magPowerU, vctr::Equals (srcUnaligned).withMargin (magMargin).withEpsilon (magEpsilon));
    REQUIRE_THAT (magPowerN, vctr::Equals (nearUnit).withMargin (magMargin).withEpsilon (magEpsilon));
    // clang-format on
}
