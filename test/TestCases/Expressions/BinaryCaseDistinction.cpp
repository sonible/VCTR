/*
  ==============================================================================
    DO NOT ALTER OR REMOVE COPYRIGHT NOTICES OR THIS FILE HEADER.

    Copyright 2026 - by sonible GmbH.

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

template <typename T, typename... U>
concept isAnyOf = (std::same_as<T, U> || ...);

template <isAnyOf<float, double, int32_t, int64_t> T>
T squareBelowOneCubeAbove (T x)
{
    if (x < T (1))
        return x * x;

    return x * x * x;
}

TEMPLATE_PRODUCT_TEST_CASE ("BinaryCaseDistinction", "[VCTR][Expressions][binaryCaseDistinction]", (DontUseAcceleration, VCTR_NATIVE_SIMD), (float, double, int32_t, int64_t) )
{
    VCTR_TEST_DEFINES (10)

    static constexpr auto threshold = ElementType (1);

    // square values below 1, cube them above
    const vctr::Vector cases = filter << vctr::binaryCaseDistinction<vctr::square, vctr::CompareOp::lessOrEqual, threshold, vctr::cube> << srcA;

    REQUIRE_THAT (cases, vctr::EqualsTransformedBy<squareBelowOneCubeAbove> (srcA).withEpsilon (0.000001));
}

template <vctr::CompareOp op, class T>
bool referenceCompare (T a, T b)
{
    if constexpr (op == vctr::CompareOp::less)           return a < b;
    if constexpr (op == vctr::CompareOp::lessOrEqual)    return a <= b;
    if constexpr (op == vctr::CompareOp::greater)        return a > b;
    if constexpr (op == vctr::CompareOp::greaterOrEqual) return a >= b;
    if constexpr (op == vctr::CompareOp::equal)          return a == b;
    if constexpr (op == vctr::CompareOp::notEqual)       return a != b;
}

template <vctr::CompareOp op, class ElementType, class Filter, class Src>
void checkCompareOp (const Filter& filter, const Src& src)
{
    // Square and cube differ at the threshold value, so choosing the wrong case for elements equal to it is detected
    static constexpr auto threshold = ElementType (2);

    const vctr::Vector cases = filter << vctr::binaryCaseDistinction<vctr::square, op, threshold, vctr::cube> << src;

    REQUIRE_THAT (cases, vctr::EqualsMappedBy ([] (ElementType x) { return referenceCompare<op> (x, threshold) ? x * x : x * x * x; }, src).withEpsilon (0.000001));
}

TEMPLATE_PRODUCT_TEST_CASE ("BinaryCaseDistinction compare operations", "[VCTR][Expressions][binaryCaseDistinction]", (DontUseAcceleration, VCTR_NATIVE_SIMD), (float, double, int32_t) )
{
    VCTR_TEST_DEFINES_IN_RANGE (-4, 4, 12)

    // A span starting at index 1 of the Vector is unaligned and not SIMD extended. With 11 elements, the evaluation
    // ends with a scalar tail after the last full SIMD register.
    auto storage = srcC;
    const auto src = storage.subSpan (1);
    REQUIRE (src.size() == 11);

    // Put values equal to the threshold at positions evaluated by SIMD registers and by the scalar tail loop
    src[1] = ElementType (2);
    src[6] = ElementType (2);
    src[10] = ElementType (2);

    using enum vctr::CompareOp;

    SECTION ("less")           { checkCompareOp<less, ElementType> (filter, src); }
    SECTION ("lessOrEqual")    { checkCompareOp<lessOrEqual, ElementType> (filter, src); }
    SECTION ("greater")        { checkCompareOp<greater, ElementType> (filter, src); }
    SECTION ("greaterOrEqual") { checkCompareOp<greaterOrEqual, ElementType> (filter, src); }
    SECTION ("equal")          { checkCompareOp<equal, ElementType> (filter, src); }
    SECTION ("notEqual")       { checkCompareOp<notEqual, ElementType> (filter, src); }
}

TEMPLATE_PRODUCT_TEST_CASE ("BinaryCaseDistinction with a case that changes the element type", "[VCTR][Expressions][binaryCaseDistinction]", (VCTR_ALL_EVALUATION_STRATEGIES), (float, int32_t) )
{
    VCTR_TEST_DEFINES (11)

    // The cast case yields a different register type than the source. Its results are converted back to the source
    // element type, so the expression has to fall back to scalar evaluation instead of blending the SIMD registers.
    using OtherType = std::conditional_t<std::same_as<ElementType, float>, int32_t, float>;
    static constexpr auto threshold = ElementType (0);

    const vctr::Vector castBelow = filter << vctr::binaryCaseDistinction<vctr::transformedByStaticCastTo<OtherType>, vctr::CompareOp::less, threshold, vctr::forward> << srcC;
    const vctr::Vector castAbove = filter << vctr::binaryCaseDistinction<vctr::forward, vctr::CompareOp::less, threshold, vctr::transformedByStaticCastTo<OtherType>> << srcC;

    const auto roundTrip = [] (ElementType x) { return ElementType (OtherType (x)); };

    REQUIRE_THAT (castBelow, vctr::EqualsMappedBy ([&] (ElementType x) { return x < threshold ? roundTrip (x) : x; }, srcC));
    REQUIRE_THAT (castAbove, vctr::EqualsMappedBy ([&] (ElementType x) { return x < threshold ? x : roundTrip (x); }, srcC));
}
