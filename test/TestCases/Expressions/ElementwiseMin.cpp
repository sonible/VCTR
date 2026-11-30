/*
  ==============================================================================
    DO NOT ALTER OR REMOVE COPYRIGHT NOTICES OR THIS FILE HEADER.

    Copyright 2026 by sonible GmbH.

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

TEMPLATE_PRODUCT_TEST_CASE ("elementWiseMin",
                            "[VCTR][Expressions][elementWiseMin]",
                            (PlatformVectorOps, VCTR_NATIVE_SIMD),
                            (float, double, int32_t, int64_t, uint32_t, uint64_t) )
{
    VCTR_TEST_DEFINES (10)

    const vctr::Vector min = filter << vctr::elementwiseMin (srcA, srcB);
    auto reference = vctr::Vector (srcA.size(), [&] (auto n) { return std::min (srcA[n], srcB[n]); });

    REQUIRE_THAT (min, vctr::Equals (reference));
}

TEMPLATE_PRODUCT_TEST_CASE ("elementWiseMin of mixed or SIMD-unsupported element types", "[VCTR][Expressions][elementWiseMin]", (VCTR_ALL_EVALUATION_STRATEGIES), (VCTR_ELEMENT_TYPE_PAIRS_WITHOUT_COMMON_SIMD_REGISTER))
{
    [[maybe_unused]] constexpr auto& filter = TestType::filter;
    const auto [a, b] = TestType::ElementType::sources();
    using Common = std::common_type_t<typename TestType::ElementType::First, typename TestType::ElementType::Second>;

    const vctr::Vector filtered = filter << vctr::elementwiseMin (a, b);
    const vctr::Vector unfiltered = vctr::elementwiseMin (a, b);

    for (size_t i = 0; i < a.size(); ++i)
    {
        REQUIRE (filtered[i] == std::min (Common (a[i]), Common (b[i])));
        REQUIRE (unfiltered[i] == std::min (Common (a[i]), Common (b[i])));
    }
}
