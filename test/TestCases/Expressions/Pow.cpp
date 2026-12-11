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

#include <vctr_test_utils/vctr_test_common.h>

TEMPLATE_PRODUCT_TEST_CASE ("Pow", "[VCTR][Expressions][pow]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, int64_t, std::complex<float>, std::complex<double>))
{
    VCTR_TEST_DEFINES_IN_RANGE (0, 15, 10)

    // For non-integral values we want to test with negative exponents
    constexpr int scalarExponent = std::is_integral_v<ElementType> ? 5 : -4;
    constexpr int scalarBaseA = 3;
    constexpr int scalarBaseB = 4;
    
    const auto power = [] (ElementType base, ElementType exp) { return std::pow (base, exp); };
    const auto powerConstantExp = [] (ElementType base) { return std::pow (base, ElementType (scalarExponent)); };
    const auto powerScalarBaseA = [] (ElementType exp) { return std::pow (ElementType (scalarBaseA), exp); };
    const auto powerScalarBaseB = [] (ElementType exp) { return std::pow (ElementType (scalarBaseB), exp); };

    constexpr auto epsilon = 0.001;

    SECTION ("Vector raised to the power of Vector")
    {
        const vctr::Vector p = filter << vctr::pow (srcA, srcB);
        REQUIRE_THAT (p, vctr::EqualsMappedBy (power, srcA, srcB).withEpsilon (epsilon));
    }

    SECTION ("Base is an expression without SIMD support")
    {
        const vctr::Vector p = filter << vctr::pow (vctr::transformedBy ([] (ElementType v) { return v; }) << srcA, srcB);
        REQUIRE_THAT (p, vctr::EqualsMappedBy (power, srcA, srcB).withEpsilon (epsilon));
    }

    SECTION ("Vector raised to the power of a single value")
    {
        const vctr::Vector p = filter << vctr::pow (srcA, ElementType (scalarExponent));
        REQUIRE_THAT (p, vctr::EqualsMappedBy (powerConstantExp, srcA).withEpsilon (epsilon));
    }

    SECTION ("Single value raised to the power of Vector")
    {
        const vctr::Vector p = filter << vctr::pow (ElementType (scalarBaseA), srcA);
        REQUIRE_THAT (p, vctr::EqualsMappedBy (powerScalarBaseA, srcA).withEpsilon (epsilon));
    }

    // Negative bases need integer exponents to give real results. For complex numbers, the result has an imaginary part
    // that is only rounding noise and differs between pow implementations, so they are not compared here.
    if constexpr (! vctr::is::complexFloatNumber<ElementType>)
    {
        SECTION ("Negative single value raised to the power of Vector")
        {
            vctr::Vector<ElementType> intExponents (srcA.size());
            for (size_t i = 0; i < srcA.size(); ++i)
                intExponents[i] = ElementType (int (srcA[i]));

            const vctr::Vector p = filter << vctr::pow (ElementType (-2), intExponents);
            REQUIRE_THAT (p, vctr::EqualsMappedBy ([] (ElementType exp) { return std::pow (ElementType (-2), exp); }, intExponents).withEpsilon (epsilon));
        }
    }

    SECTION ("Vector raised to the power of a compile time constant value")
    {
        const vctr::Vector p = filter << vctr::powConstantExponent<scalarExponent> << srcA;
        REQUIRE_THAT (p, vctr::EqualsMappedBy (powerConstantExp, srcA).withEpsilon (epsilon));
    }

    SECTION ("Compile time constant value raised to the power of Vector")
    {
        const vctr::Vector p = filter << vctr::powConstantBase<scalarBaseB> << srcA;
        REQUIRE_THAT (p, vctr::EqualsMappedBy (powerScalarBaseB, srcA).withEpsilon (epsilon));
    }
}

template <class T, auto base>
using PowConstantBaseOfVector = vctr::expressions::PowConstantBase<std::dynamic_extent, const vctr::Vector<T>&, vctr::Constant<base>>;

template <class T, auto base>
constexpr bool hasPlatformVectorOp = vctr::has::evalNextVectorOpInExpressionChain<PowConstantBaseOfVector<T, base>, T>;

TEST_CASE ("PowConstantBase uses platform vector ops only for positive real bases", "[VCTR][Expressions][pow]")
{
    // The platform vector ops compute base^x as exp (x * ln (base)), which needs a positive base
    constexpr bool platformOpsAvailable = vctr::Config::platformApple || vctr::Config::hasIPP;

    STATIC_REQUIRE (hasPlatformVectorOp<float, 2> == platformOpsAvailable);
    STATIC_REQUIRE (hasPlatformVectorOp<double, 2> == platformOpsAvailable);
    STATIC_REQUIRE_FALSE (hasPlatformVectorOp<float, -2>);
    STATIC_REQUIRE_FALSE (hasPlatformVectorOp<double, 0>);
    STATIC_REQUIRE_FALSE (hasPlatformVectorOp<std::complex<float>, 2>);
    STATIC_REQUIRE_FALSE (hasPlatformVectorOp<std::complex<double>, 2>);
}
