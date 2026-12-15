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

template <vctr::is::realNumber T>
int16_t toInt16Plus1 (T in) { return int16_t (in + T (1)); }

template <vctr::is::realNumber T>
double toDoublePlus1 (T in) { return double (in + T (1)); }

template <vctr::is::realNumber T>
std::string toStringPlus1 (T in) { return std::to_string (in + T (1)); }

namespace
{
// Like juce::var, this can be constructed from and converted to a float, so std::common_type<VarLike, float> has no type
struct VarLike
{
    VarLike() = default;
    VarLike (int v) : value (v) {}
    VarLike (double v) : value (v) {}

    operator float() const { return float (value); }
    operator double() const { return value; }

    double value = 0.0;
};
} // namespace

TEST_CASE ("TransformedByStaticCast to a class type without a common type with the source", "[VCTR][Expressions][transformation]")
{
    // MSVC instantiates the ExpressionTypes of the cast expression, which needs a common element type
    using Types = vctr::ExpressionTemplateBase::ExpressionTypes<VarLike, vctr::Vector<float>>;
    STATIC_REQUIRE (std::same_as<Types::CommonSrcElement::Type, float>);
    STATIC_REQUIRE (std::same_as<Types::CommonElement::Type, VarLike>);
    STATIC_REQUIRE_FALSE (Types::CommonElement::isRealFloat);

    // Types with a common type are unchanged
    using IntFloatTypes = vctr::ExpressionTemplateBase::ExpressionTypes<int32_t, vctr::Vector<float>>;
    STATIC_REQUIRE (std::same_as<IntFloatTypes::CommonElement::Type, float>);

    const vctr::Vector<VarLike> converted = vctr::transformedByStaticCastTo<VarLike> << vctr::Vector<float> { 1.0f, 2.5f };
    REQUIRE (converted.size() == 2);
    REQUIRE (converted[0].value == 1.0);
    REQUIRE (converted[1].value == 2.5);
}

TEST_CASE ("TransformedByDynamicCast", "[VCTR][Expressions][transformation]")
{
    struct A
    {
        virtual ~A() = default;
        int a;
    };

    struct B
    {
        virtual ~B() = default;
        int b;
    };

    struct C : A, B
    {
        C (int x, int y)
        {
            a = x;
            b = y;
        }

        ~C() override = default;
    };

    vctr::Array<B*, 2> bs { new C (1, 2), new C (3, 4) };

    vctr::Array aPtrs = vctr::transformedByDynamicCastTo<A*> << bs;
    vctr::Array aVals = vctr::transformedByStaticCastTo<A> << vctr::transformedByDynamicCastTo<A&> << vctr::transformedBy ([] (B* b)-> B& { return *b; }) << bs;

    // The cast should have succeeded for all
    REQUIRE (aPtrs.all ([] (A* a) { return a != nullptr; }));

    REQUIRE (aPtrs[0]->a == 1);
    REQUIRE (aPtrs[1]->a == 3);
    REQUIRE (aVals[0].a == 1);
    REQUIRE (aVals[1].a == 3);

    // This cast should fail. Suppress assertion outputs for that case
    vctr::Array invalid = vctr::transformedByDynamicCastTo<std::string*, false> << bs;
    REQUIRE (invalid.allElementsEqual (nullptr));

    bs.forEach ([] (B* b) { delete b; });
}

TEMPLATE_PRODUCT_TEST_CASE ("TransformedByStaticCast", "[VCTR][Expressions][transformation]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int16_t, int32_t, int64_t))
{
    VCTR_TEST_DEFINES (10)

    // Testing the cast on an expression to verify that the loop based vector op implementation works
    vctr::Vector castedToInt16 = filter << vctr::transformedByStaticCastTo<int16_t> << (srcA + ElementType (1));
    vctr::Vector castedToDouble = filter << vctr::transformedByStaticCastTo<double> << (srcA + ElementType (1));

    REQUIRE_THAT (castedToInt16, vctr::EqualsTransformedBy<toInt16Plus1> (srcA));
    REQUIRE_THAT (castedToDouble, vctr::EqualsTransformedBy<toDoublePlus1> (srcA));
}

TEMPLATE_PRODUCT_TEST_CASE ("TransformedByStaticCast between int32 and float", "[VCTR][Expressions][transformation]", (VCTR_ALL_EVALUATION_STRATEGIES), (float))
{
    VCTR_TEST_DEFINES (11)

    // Fractional values, so that truncating and rounding conversions give different results
    vctr::Vector<float> floats (srcC.size());
    for (size_t i = 0; i < floats.size(); ++i)
        floats[i] = srcC[i] + (i % 2 == 0 ? 0.7f : -0.7f);

    const vctr::Vector<int32_t> ints = vctr::transformedByStaticCastTo<int32_t> << srcC;

    const vctr::Vector toInt = filter << vctr::transformedByStaticCastTo<int32_t> << floats;
    REQUIRE_THAT (toInt, vctr::EqualsMappedBy ([] (float x) { return int32_t (x); }, floats));

    const vctr::Vector toFloat = filter << vctr::transformedByStaticCastTo<float> << ints;
    REQUIRE_THAT (toFloat, vctr::EqualsMappedBy ([] (int32_t x) { return float (x); }, ints));

    const vctr::Vector toFloatChained = filter << vctr::transformedByStaticCastTo<float> << (ints + ints);
    REQUIRE_THAT (toFloatChained, vctr::EqualsMappedBy ([] (int32_t x) { return float (x + x); }, ints));
}

TEMPLATE_PRODUCT_TEST_CASE ("TransformedByStaticCast between int32 and float through unaligned spans", "[VCTR][Expressions][transformation]", (VCTR_ALL_EVALUATION_STRATEGIES), (float))
{
    VCTR_TEST_DEFINES (12)

    // Spans starting at index 1 of the Vectors are unaligned and not SIMD extended. With 11 elements, the evaluation
    // ends with a scalar tail after the last full SIMD register.
    vctr::Vector<float> floatStorage (srcC.size());
    for (size_t i = 0; i < floatStorage.size(); ++i)
        floatStorage[i] = srcC[i] + (i % 2 == 0 ? 0.7f : -0.7f);

    const vctr::Vector<int32_t> intStorage = vctr::transformedByStaticCastTo<int32_t> << srcC;

    const auto floats = floatStorage.subSpan (1);
    const auto ints = intStorage.subSpan (1);
    REQUIRE (floats.size() == 11);

    SECTION ("Deduced Vector destination")
    {
        const vctr::Vector toInt = filter << vctr::transformedByStaticCastTo<int32_t> << floats;
        const vctr::Vector toFloat = filter << vctr::transformedByStaticCastTo<float> << ints;

        REQUIRE_THAT (toInt, vctr::EqualsMappedBy ([] (float x) { return int32_t (x); }, floats));
        REQUIRE_THAT (toFloat, vctr::EqualsMappedBy ([] (int32_t x) { return float (x); }, ints));
    }

    SECTION ("Unaligned Span destination")
    {
        vctr::Vector<int32_t> toIntStorage (12, 0);
        vctr::Vector<float> toFloatStorage (12, 0.0f);
        auto toInt = toIntStorage.subSpan (1);
        auto toFloat = toFloatStorage.subSpan (1);

        toInt = filter << vctr::transformedByStaticCastTo<int32_t> << floats;
        toFloat = filter << vctr::transformedByStaticCastTo<float> << ints;

        REQUIRE_THAT (toInt, vctr::EqualsMappedBy ([] (float x) { return int32_t (x); }, floats));
        REQUIRE_THAT (toFloat, vctr::EqualsMappedBy ([] (int32_t x) { return float (x); }, ints));
        REQUIRE (toIntStorage[0] == 0);
        REQUIRE (toFloatStorage[0] == 0.0f);
    }
}

TEMPLATE_PRODUCT_TEST_CASE ("TransformedBy", "[VCTR][Expressions][transformation]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double, int32_t, int64_t))
{
    VCTR_TEST_DEFINES (10)

    int counter = 0;

    // There are different code paths for copyable and non-copyable function objects.
    // These two variations cover both cases.
    vctr::Vector convertedToString          = filter << vctr::transformedBy ([] (auto n) { return std::to_string (n); }) << (srcA + ElementType (1));
    vctr::Vector convertedToStringWithCount = filter << vctr::transformedBy ([&] (auto n) { ++counter; return std::to_string (n); }) << (srcA + ElementType (1));

    REQUIRE_THAT (convertedToString, vctr::EqualsTransformedBy<toStringPlus1> (srcA));
    REQUIRE_THAT (convertedToStringWithCount, vctr::EqualsTransformedBy<toStringPlus1> (srcA));

    REQUIRE (counter == 10);
}

TEMPLATE_PRODUCT_TEST_CASE ("Expressions assigned to a destination of another element type", "[VCTR][Expressions][transformation]", (VCTR_ALL_EVALUATION_STRATEGIES), (float))
{
    VCTR_TEST_DEFINES (11)

    // The expression's element type differs from the destination's, so the destination converts element-wise
    vctr::Vector<float> floats (srcC.size());
    for (size_t i = 0; i < floats.size(); ++i)
        floats[i] = srcC[i] + (i % 2 == 0 ? 0.7f : -0.7f);

    const vctr::Vector<int32_t> ints = vctr::transformedByStaticCastTo<int32_t> << srcC;

    const auto intToFloatToDouble = [] (int32_t x) { return double (float (x)); };
    const auto floatToIntToInt64 = [] (float x) { return int64_t (int32_t (x)); };

    SECTION ("Construction")
    {
        const vctr::Vector<double> toDouble = filter << vctr::transformedByStaticCastTo<float> << ints;
        const vctr::Vector<int64_t> toInt64 = filter << vctr::transformedByStaticCastTo<int32_t> << floats;
        const vctr::Vector<double> sumToDouble = filter << (floats + floats);

        REQUIRE_THAT (toDouble, vctr::EqualsMappedBy (intToFloatToDouble, ints));
        REQUIRE_THAT (toInt64, vctr::EqualsMappedBy (floatToIntToInt64, floats));
        REQUIRE_THAT (sumToDouble, vctr::EqualsMappedBy ([] (float x) { return double (x + x); }, floats));
    }

    SECTION ("Assignment")
    {
        vctr::Vector<double> toDouble (ints.size());
        vctr::Vector<int64_t> toInt64 (floats.size());
        vctr::Vector<double> sumToDouble (floats.size());

        toDouble = filter << vctr::transformedByStaticCastTo<float> << ints;
        toInt64 = filter << vctr::transformedByStaticCastTo<int32_t> << floats;
        sumToDouble = filter << (floats + floats);

        REQUIRE_THAT (toDouble, vctr::EqualsMappedBy (intToFloatToDouble, ints));
        REQUIRE_THAT (toInt64, vctr::EqualsMappedBy (floatToIntToInt64, floats));
        REQUIRE_THAT (sumToDouble, vctr::EqualsMappedBy ([] (float x) { return double (x + x); }, floats));
    }
}
