/*
  ==============================================================================
    DO NOT ALTER OR REMOVE COPYRIGHT NOTICES OR THIS FILE HEADER.

    Copyright 2022 by sonible GmbH.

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

template <int bound, vctr::is::realNumber T>
auto clampLow (T x) { return std::max (x, T (bound)); }

template <int bound, vctr::is::realNumber T>
auto clampHigh (T x) { return std::min (x, T (bound)); }

template <int lo, int hi, vctr::is::realNumber T>
auto clamp (T x) { return std::clamp (x, T (lo), T (hi)); }

template <int bound, int factor, vctr::is::realNumber T>
auto clampLowMultiply (T x) { return std::max (x, T (bound)) * T (factor); }

TEMPLATE_PRODUCT_TEST_CASE ("ClampLow", "[VCTR][Expressions][clamp]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, int64_t) )
{
    VCTR_TEST_DEFINES (10)

    SECTION ("clampLowByConstant")
    {
        const vctr::Vector res = filter << vctr::clampLowByConstant<-2> << srcA;
        REQUIRE_THAT (res, vctr::EqualsTransformedBy<clampLow<-2>> (srcA));
    }

    SECTION ("clampLow")
    {
        const vctr::Vector res = filter << vctr::clampLow (ElementType (4)) << srcA;
        REQUIRE_THAT (res, vctr::EqualsTransformedBy<clampLow<4>> (srcA));
    }

    SECTION ("clampHighByConstant")
    {
        const vctr::Vector res = filter << vctr::clampHighByConstant<3> << srcA;
        REQUIRE_THAT (res, vctr::EqualsTransformedBy<clampHigh<3>> (srcA));
    }

    SECTION ("clampHigh")
    {
        const vctr::Vector res = filter << vctr::clampHigh (ElementType (-3)) << srcA;
        REQUIRE_THAT (res, vctr::EqualsTransformedBy<clampHigh<-3>> (srcA));
    }

    SECTION ("clampByConstant")
    {
        const vctr::Vector res = filter << vctr::clampByConstant<-6, 4> << srcA;
        REQUIRE_THAT (res, (vctr::EqualsTransformedBy<clamp<-6, 4>> (srcA)));
    }

    SECTION ("clamp")
    {
        const vctr::Range range { ElementType (-10), ElementType (2) };

        // Testing the lower/upper bound overload
        const vctr::Vector resLowerUpper = filter << vctr::clamp (range.getStart(), range.getEnd()) << srcA;
        REQUIRE_THAT (resLowerUpper, (vctr::EqualsTransformedBy<clamp<-10, 2>> (srcA)));

        // Testing the overload that takes a range
        const vctr::Vector resRange = filter << vctr::clamp (range) << srcA;
        REQUIRE_THAT (resRange, (vctr::EqualsTransformedBy<clamp<-10, 2>> (srcA)));
    }

    SECTION ("clampToRange")
    {
        static constexpr vctr::Range range { ElementType (-1), ElementType (9) };
        const vctr::Vector res = filter << vctr::clampToRange<range> << srcA;
        REQUIRE_THAT (res, (vctr::EqualsTransformedBy<clamp<-1, 9>> (srcA)));
    }

    SECTION ("source is an expression")
    {
        // The source expression's SIMD prepare function gets inlined into the one of the clamp expression
        const vctr::Vector res = filter << vctr::clamp (ElementType (-10), ElementType (2)) << (srcA + srcB);
        const vctr::Vector resByConstant = filter << vctr::clampByConstant<-6, 4> << (srcA + srcB);

        REQUIRE_THAT (res, vctr::EqualsMappedBy ([] (ElementType a, ElementType b) { return std::clamp (ElementType (a + b), ElementType (-10), ElementType (2)); }, srcA, srcB));
        REQUIRE_THAT (resByConstant, vctr::EqualsMappedBy ([] (ElementType a, ElementType b) { return std::clamp (ElementType (a + b), ElementType (-6), ElementType (4)); }, srcA, srcB));
    }

    SECTION ("followed by scalar arithmetic")
    {
        // The clamp's SIMD prepare function gets inlined into the one of the scalar arithmetic expression
        const auto clamped = [] (ElementType x) { return std::clamp (x, ElementType (0), ElementType (10)); };
        const auto one = ElementType (1);

        const vctr::Vector plusOne = filter << (vctr::clamp (ElementType (0), ElementType (10)) << srcA) + one;
        const vctr::Vector onePlus = filter << one + (vctr::clamp (ElementType (0), ElementType (10)) << srcA);
        const vctr::Vector minusOne = filter << (vctr::clamp (ElementType (0), ElementType (10)) << srcA) - one;
        const vctr::Vector oneMinus = filter << one - (vctr::clamp (ElementType (0), ElementType (10)) << srcA);
        const vctr::Vector byConstantPlusOne = filter << (vctr::clampByConstant<0, 10> << srcA) + one;

        REQUIRE_THAT (plusOne, vctr::EqualsMappedBy ([&] (ElementType a) { return ElementType (clamped (a) + one); }, srcA));
        REQUIRE_THAT (onePlus, vctr::EqualsMappedBy ([&] (ElementType a) { return ElementType (one + clamped (a)); }, srcA));
        REQUIRE_THAT (minusOne, vctr::EqualsMappedBy ([&] (ElementType a) { return ElementType (clamped (a) - one); }, srcA));
        REQUIRE_THAT (oneMinus, vctr::EqualsMappedBy ([&] (ElementType a) { return ElementType (one - clamped (a)); }, srcA));
        REQUIRE_THAT (byConstantPlusOne, vctr::EqualsMappedBy ([&] (ElementType a) { return ElementType (clamped (a) + one); }, srcA));
    }

    SECTION ("concatenation with multiplication")
    {
        const vctr::Vector res = filter << (vctr::clampLow (ElementType (4)) << srcA) * ElementType (2);
        REQUIRE_THAT (res, (vctr::EqualsTransformedBy<clampLowMultiply<4, 2>> (srcA)));
    }
}

/** Returns 19 values, so that each special value lands in different SIMD lanes and in the scalar tail. */
template <class T>
vctr::Vector<T> nanAndSignedZeros()
{
    const std::array<T, 5> pattern { std::numeric_limits<T>::quiet_NaN(), T (-0.0), T (0.0), T (-1), T (1) };

    vctr::Vector<T> v (19);
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = pattern[i % pattern.size()];

    return v;
}

/** Compares bit-exactly with the scalar reference, so that NaN and the sign of zero are checked as well. */
template <class Result, class Src, class Ref>
void requireSameAsScalar (const Result& result, const Src& src, Ref&& ref)
{
    REQUIRE (result.size() == src.size());

    for (size_t i = 0; i < src.size(); ++i)
    {
        INFO ("index " << i << ", input " << src[i]);
        const auto expected = ref (src[i]);

        if (std::isnan (expected))
        {
            REQUIRE (std::isnan (result[i]));
        }
        else
        {
            REQUIRE (result[i] == expected);
            REQUIRE (std::signbit (result[i]) == std::signbit (expected));
        }
    }
}

TEMPLATE_PRODUCT_TEST_CASE ("Clamp passes NaN and the sign of zero through", "[VCTR][Expressions][clamp]", (VCTR_NATIVE_SIMD), (float, double) )
{
    using ElementType = typename TestType::ElementType;
    [[maybe_unused]] constexpr auto& filter = TestType::filter;

    const auto src = nanAndSignedZeros<ElementType>();

    for (const auto bound : { ElementType (0.0), ElementType (-0.0) })
    {
        INFO ("bound " << (std::signbit (bound) ? "-0" : "+0"));

        const vctr::Vector low = filter << vctr::clampLow (bound) << src;
        const vctr::Vector high = filter << vctr::clampHigh (bound) << src;
        const vctr::Vector lowHigh = filter << vctr::clamp (bound, bound) << src;

        requireSameAsScalar (low, src, [&] (ElementType x) { return std::max (x, bound); });
        requireSameAsScalar (high, src, [&] (ElementType x) { return std::min (x, bound); });
        requireSameAsScalar (lowHigh, src, [&] (ElementType x) { return std::clamp (x, bound, bound); });
    }

    const vctr::Vector lowByConstant = filter << vctr::clampLowByConstant<0> << src;
    const vctr::Vector highByConstant = filter << vctr::clampHighByConstant<0> << src;
    const vctr::Vector lowHighByConstant = filter << vctr::clampByConstant<0, 0> << src;

    requireSameAsScalar (lowByConstant, src, [] (ElementType x) { return std::max (x, ElementType (0)); });
    requireSameAsScalar (highByConstant, src, [] (ElementType x) { return std::min (x, ElementType (0)); });
    requireSameAsScalar (lowHighByConstant, src, [] (ElementType x) { return std::clamp (x, ElementType (0), ElementType (0)); });
}

TEMPLATE_PRODUCT_TEST_CASE ("Clamp unsigned and unaligned", "[VCTR][Expressions][clamp]", (VCTR_ALL_EVALUATION_STRATEGIES), (float, int32_t, uint32_t) )
{
    VCTR_TEST_DEFINES_IN_RANGE (0, 100, 11)

    SECTION ("clampLow")
    {
        const vctr::Vector res = filter << vctr::clampLow (ElementType (20)) << srcUnaligned;
        REQUIRE_THAT (res, vctr::EqualsTransformedBy<clampLow<20>> (srcUnaligned));
    }

    SECTION ("clampHigh")
    {
        const vctr::Vector res = filter << vctr::clampHigh (ElementType (70)) << srcUnaligned;
        REQUIRE_THAT (res, vctr::EqualsTransformedBy<clampHigh<70>> (srcUnaligned));
    }

    SECTION ("clamp")
    {
        const vctr::Vector res = filter << vctr::clamp (ElementType (20), ElementType (70)) << srcUnaligned;
        REQUIRE_THAT (res, (vctr::EqualsTransformedBy<clamp<20, 70>> (srcUnaligned)));
    }

    SECTION ("clampByConstant")
    {
        const vctr::Vector res = filter << vctr::clampByConstant<20, 70> << srcUnaligned;
        REQUIRE_THAT (res, (vctr::EqualsTransformedBy<clamp<20, 70>> (srcUnaligned)));
    }
}
