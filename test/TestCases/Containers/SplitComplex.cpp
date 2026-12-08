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

#include <vctr_test_utils/vctr_split_complex_test_common.h>

namespace
{
//==============================================================================
// Reference implementations using std::complex, to compare the split complex results against.
template <std::floating_point T>
std::complex<T> addition (std::complex<T> a, std::complex<T> b) { return a + b; }

template <std::floating_point T>
std::complex<T> subtraction (std::complex<T> a, std::complex<T> b) { return a - b; }

template <std::floating_point T>
std::complex<T> multiplication (std::complex<T> a, std::complex<T> b) { return a * b; }

template <std::floating_point T>
std::complex<T> division (std::complex<T> a, std::complex<T> b) { return a / b; }

template <std::floating_point T>
std::complex<T> multiplicationWithConjugate (std::complex<T> a, std::complex<T> b) { return a * std::conj (b); }

template <std::floating_point T>
std::complex<T> multiplyAccumulate (std::complex<T> acc, std::complex<T> b) { return acc + acc * b; }

template <std::floating_point T>
std::complex<T> multiplySubtract (std::complex<T> acc, std::complex<T> b) { return acc - acc * b; }

template <std::floating_point T>
std::complex<T> square (std::complex<T> a) { return a * a; }

template <std::floating_point T>
std::complex<T> conjugate (std::complex<T> a) { return std::conj (a); }
} // namespace

//==============================================================================
// Construction
//==============================================================================

TEMPLATE_TEST_CASE ("SplitComplexVector Constructors", "[VCTR][SplitComplex][Constructor]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    // Default constructor
    vctr::SplitComplexVector<TestType> empty;
    REQUIRE (empty.empty());
    REQUIRE (empty.size() == 0);

    // Size constructor initialises all values to zero
    vctr::SplitComplexVector<TestType> sized (5);
    REQUIRE (sized.size() == 5);
    REQUIRE_THAT (sized.real(), vctr::AllElementsEqualTo (TestType (0)));
    REQUIRE_THAT (sized.imag(), vctr::AllElementsEqualTo (TestType (0)));

    // Real and imaginary part constructor copies the parts into separate buffers
    const vctr::Vector<TestType> re { 1, 2, 3 };
    const vctr::Vector<TestType> im { 4, 5, 6 };
    vctr::SplitComplexVector<TestType> fromParts (re, im);
    REQUIRE_THAT (fromParts.real(), vctr::Equals (re));
    REQUIRE_THAT (fromParts.imag(), vctr::Equals (im));
    REQUIRE (fromParts.real().data() != re.data());
    REQUIRE (fromParts.real().data() != fromParts.imag().data());

    // Interleaved constructor deinterleaves the values
    vctr::SplitComplexVector<TestType> fromInterleaved (srcA);
    REQUIRE (fromInterleaved.size() == srcA.size());
    REQUIRE_THAT (interleaved (fromInterleaved), vctr::Equals (srcA));

    // Class template argument deduction from interleaved containers
    static_assert (std::same_as<decltype (vctr::SplitComplexBase (srcA)), vctr::SplitComplexVector<TestType>>);

    // Copy constructor
    auto copied = fromInterleaved;
    REQUIRE_THAT (interleaved (copied), vctr::Equals (srcA));
    REQUIRE (copied.real().data() != fromInterleaved.real().data());

    // Move constructor takes over the buffers
    const auto* realData = copied.real().data();
    const auto* imagData = copied.imag().data();
    auto moved = std::move (copied);
    REQUIRE_THAT (interleaved (moved), vctr::Equals (srcA));
    REQUIRE (moved.real().data() == realData);
    REQUIRE (moved.imag().data() == imagData);
}

TEMPLATE_TEST_CASE ("SplitComplexArray Constructors", "[VCTR][SplitComplex][Constructor]", float, double)
{
    using Complex = std::complex<TestType>;
    using SplitComplexArray = vctr::SplitComplexArray<TestType, 17>;

    constexpr auto srcA = UnitTestValues<Complex>::template array<17, 0>();

    // The size is fixed at compile time
    static_assert (! std::is_constructible_v<SplitComplexArray, size_t>);
    static_assert (! requires (SplitComplexArray& a) { a.resize (size_t (3)); });

    // Default constructor
    SplitComplexArray uninitialized;
    REQUIRE (uninitialized.size() == 17);
    REQUIRE (uninitialized.real().size() == 17);
    REQUIRE (uninitialized.imag().size() == 17);

    // Real and imaginary part constructor
    const vctr::Array<TestType, 2> re { TestType (1), TestType (2) };
    const vctr::Array<TestType, 2> im { TestType (3), TestType (4) };
    vctr::SplitComplexArray<TestType, 2> fromParts (re, im);
    REQUIRE (fromParts.get (0) == Complex (1, 3));
    REQUIRE (fromParts.get (1) == Complex (2, 4));

    // Interleaved constructor deinterleaves the values
    const SplitComplexArray fromInterleaved (srcA);
    REQUIRE_THAT (interleaved (fromInterleaved), vctr::Equals (srcA));

    // Class template argument deduction from interleaved containers
    static_assert (std::same_as<decltype (vctr::SplitComplexBase (srcA)), SplitComplexArray>);
}

TEMPLATE_TEST_CASE ("SplitComplex Conversion between container types", "[VCTR][SplitComplex][Constructor]", float, double)
{
    using Complex = std::complex<TestType>;
    using SplitComplexArray = vctr::SplitComplexArray<TestType, 17>;

    constexpr auto srcA = UnitTestValues<Complex>::template array<17, 0>();

    SplitComplexArray array (srcA);

    // Owning containers copy the data
    vctr::SplitComplexVector<TestType> vectorFromArray (array);
    REQUIRE_THAT (interleaved (vectorFromArray), vctr::Equals (srcA));
    REQUIRE (vectorFromArray.real().data() != array.real().data());

    const SplitComplexArray arrayFromVector (vectorFromArray);
    REQUIRE_THAT (interleaved (arrayFromVector), vctr::Equals (srcA));

    // Views returned by const owning containers are read-only, views of a const span are not (just like vctr::Span)
    static_assert (std::same_as<typename decltype (std::as_const (array).real())::element_type, const TestType>);
    static_assert (std::same_as<typename decltype (std::declval<const vctr::SplitComplexSpan<TestType>&>().real())::element_type, TestType>);

    // Spans refer to the data
    vctr::SplitComplexSpan<TestType> span (array);
    REQUIRE (span.size() == array.size());
    REQUIRE (span.real().data() == array.real().data());
    REQUIRE (span.imag().data() == array.imag().data());

    const vctr::SplitComplexSpan<const TestType> constSpan (arrayFromVector);
    REQUIRE (constSpan.real().data() == arrayFromVector.real().data());
    REQUIRE (constSpan.imag().data() == arrayFromVector.imag().data());

    // A vector constructed from a span copies the data
    vctr::SplitComplexVector<TestType> vectorFromSpan (span);
    REQUIRE_THAT (interleaved (vectorFromSpan), vctr::Equals (srcA));
    REQUIRE (vectorFromSpan.real().data() != array.real().data());
}

//==============================================================================
// Spans
//==============================================================================

TEMPLATE_TEST_CASE ("SplitComplexSpan", "[VCTR][SplitComplex][Span]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    auto vector = splitA;

    // Writing through a mutable span modifies the viewed container
    vctr::SplitComplexSpan<TestType> span (vector);
    span.set (2, Complex (42, -42));
    REQUIRE (vector.get (2) == Complex (42, -42));

    // A span can view two separate real valued containers
    vctr::Vector<TestType> re { 1, 2 };
    vctr::Vector<TestType> im { 3, 4 };
    vctr::SplitComplexSpan<TestType> partsSpan (re, im);
    partsSpan.set (0, 10, 20);
    REQUIRE (re[0] == TestType (10));
    REQUIRE (im[0] == TestType (20));

    // Assigning a span of the same type copies the viewed elements, it doesn't rebind the span
    auto target = splitB;
    vctr::SplitComplexSpan<TestType> targetSpan (target);
    vctr::SplitComplexSpan<TestType> sourceSpan (vector);

    targetSpan = sourceSpan;
    REQUIRE_THAT (interleaved (target), vctr::Equals (interleaved (vector)));
    REQUIRE (targetSpan.real().data() == target.real().data());
    REQUIRE (targetSpan.imag().data() == target.imag().data());

    // Same for a temporary span
    auto otherTarget = splitB;
    vctr::SplitComplexSpan<TestType> otherTargetSpan (otherTarget);
    otherTargetSpan = vctr::SplitComplexSpan<TestType> (vector);
    REQUIRE_THAT (interleaved (otherTarget), vctr::Equals (interleaved (vector)));
    REQUIRE (otherTargetSpan.real().data() == otherTarget.real().data());
}

TEMPLATE_TEST_CASE ("SplitComplexSpan with const value type", "[VCTR][SplitComplex][Span]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    using ConstSpan = vctr::SplitComplexSpan<const TestType>;

    // A span of const values is read only, even if the span itself is not const
    static_assert (! ConstSpan::isMutable);
    static_assert (std::same_as<typename ConstSpan::element_type, const TestType>);
    static_assert (std::same_as<typename decltype (std::declval<ConstSpan&>().real())::element_type, const TestType>);
    static_assert (std::same_as<typename decltype (std::declval<ConstSpan&>().imag())::element_type, const TestType>);
    static_assert (! requires (ConstSpan& s) { s.set (size_t (0), Complex()); });
    static_assert (! requires (ConstSpan& s) { s.fill (Complex()); });
    static_assert (! requires (ConstSpan& s) { s = splitB; });
    static_assert (! requires (ConstSpan& s, const ConstSpan& other) { s = other; });

    // It can view const and non-const containers
    auto vector = splitA;
    ConstSpan fromMutable (vector);
    ConstSpan fromConst (splitA);

    REQUIRE (fromMutable.real().data() == vector.real().data());
    REQUIRE (fromConst.imag().data() == splitA.imag().data());
    REQUIRE_THAT (interleaved (fromConst), vctr::Equals (srcA));
}

TEMPLATE_TEST_CASE ("SplitComplex with const container type", "[VCTR][SplitComplex]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    using ConstVectorType = vctr::SplitComplexBase<const vctr::Vector<TestType>>;
    using ConstSpanType = vctr::SplitComplexBase<const vctr::Span<TestType>>;

    // The const qualifier of the container type is ignored, only a const value type makes the elements read-only
    static_assert (std::same_as<typename ConstVectorType::ContainerType, vctr::Vector<TestType>>);
    static_assert (std::same_as<typename ConstSpanType::ContainerType, vctr::Span<TestType>>);
    static_assert (ConstVectorType::isMutable);
    static_assert (ConstSpanType::isMutable);

    ConstVectorType vector (splitA);
    REQUIRE_THAT (interleaved (vector), vctr::Equals (srcA));

    vector = splitB;
    REQUIRE_THAT (interleaved (vector), vctr::Equals (srcB));

    ConstSpanType span (vector);
    REQUIRE (span.real().data() == vector.real().data());

    span *= splitA;
    REQUIRE_THAT (interleaved (vector), vctr::EqualsTransformedBy<multiplication> (srcB, srcA).withEpsilon().withMargin (margin<TestType>));
}

//==============================================================================
// Member functions
//==============================================================================

TEMPLATE_TEST_CASE ("SplitComplex Member Functions", "[VCTR][SplitComplex][MemberFunctions]", float, double)
{
    using Complex = std::complex<TestType>;

    vctr::SplitComplexVector<TestType> v (3);

    // set and element access
    v.set (0, Complex (1, 2));
    v.set (1, 3, 4);
    REQUIRE (v.get (0) == Complex (1, 2));
    REQUIRE (v.get (1) == Complex (3, 4));
    REQUIRE (v.real()[1] == TestType (3));
    REQUIRE (v.imag()[1] == TestType (4));

    // fill
    v.fill (Complex (7, -7));
    REQUIRE_THAT (v.real(), vctr::AllElementsEqualTo (TestType (7)));
    REQUIRE_THAT (v.imag(), vctr::AllElementsEqualTo (TestType (-7)));

    // fill with zero keeps the size
    v.fill ({});
    REQUIRE (v.size() == 3);
    REQUIRE_THAT (v.real(), vctr::AllElementsEqualTo (TestType (0)));
    REQUIRE_THAT (v.imag(), vctr::AllElementsEqualTo (TestType (0)));

    // resize
    v.resize (5);
    REQUIRE (v.size() == 5);
    REQUIRE (v.real().size() == 5);
    REQUIRE (v.imag().size() == 5);

    v.resize (0);
    REQUIRE (v.empty());

    // clear removes all elements, like std::vector::clear
    v.resize (4);
    v.clear();
    REQUIRE (v.empty());
    REQUIRE (v.real().empty());
    REQUIRE (v.imag().empty());

    // resize and clear are only available for a SplitComplexVector
    static_assert (! requires (vctr::SplitComplexArray<TestType, 3>& a) { a.clear(); });
    static_assert (! requires (vctr::SplitComplexSpan<TestType>& s) { s.clear(); });
    static_assert (! requires (vctr::SplitComplexSpan<TestType>& s) { s.resize (size_t (3)); });
}

TEMPLATE_TEST_CASE ("SplitComplex Assignment", "[VCTR][SplitComplex][Assignment]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    // From interleaved data
    vctr::SplitComplexVector<TestType> fromInterleaved (srcA.size());
    fromInterleaved = srcA;
    REQUIRE_THAT (interleaved (fromInterleaved), vctr::Equals (srcA));

    // From another split complex container
    vctr::SplitComplexVector<TestType> fromVector (splitB.size());
    fromVector = splitB;
    REQUIRE_THAT (interleaved (fromVector), vctr::Equals (srcB));

    vctr::SplitComplexArray<TestType, 17> fromOtherContainerType;
    fromOtherContainerType = splitA;
    REQUIRE_THAT (interleaved (fromOtherContainerType), vctr::Equals (srcA));

    // Assigning to a span writes to the viewed container
    vctr::SplitComplexVector<TestType> target (srcA.size());
    vctr::SplitComplexSpan<TestType> targetSpan (target);
    targetSpan = splitA;
    REQUIRE_THAT (interleaved (target), vctr::Equals (srcA));

    // Assigning an expression resizes a SplitComplexVector
    vctr::SplitComplexVector<TestType> resized;
    resized = splitA + splitB;
    REQUIRE_THAT (interleaved (resized), vctr::EqualsTransformedBy<addition> (srcA, srcB).withEpsilon());
}

//==============================================================================
// Math
//==============================================================================

/*  The destination of these assignments is also one of the sources. Since the real and the imaginary result both depend
    on the real and the imaginary source values, this only works if both results are evaluated before any of them is
    written back to the destination.
 */
TEMPLATE_TEST_CASE ("SplitComplex In Place Math", "[VCTR][SplitComplex][Expressions]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    const auto requireInPlaceResult = [&] (auto&& assignInPlace, auto matcher) {
        auto x = splitA;
        assignInPlace (x);
        REQUIRE_THAT (interleaved (x), std::move (matcher).withEpsilon().withMargin (margin<TestType>));
    };

    // clang-format off
    requireInPlaceResult ([&] (auto& x) { x = x * splitB; },                        vctr::EqualsTransformedBy<multiplication>              (srcA, srcB));
    requireInPlaceResult ([&] (auto& x) { x = splitB * x; },                        vctr::EqualsTransformedBy<multiplication>              (srcA, srcB));
    requireInPlaceResult ([&] (auto& x) { x = x / splitB; },                        vctr::EqualsTransformedBy<division>                    (srcA, srcB));
    requireInPlaceResult ([&] (auto& x) { x = vctr::multiplyConjugate (x, splitB); }, vctr::EqualsTransformedBy<multiplicationWithConjugate> (srcA, srcB));
    requireInPlaceResult ([&] (auto& x) { x = x + x * splitB; },                    vctr::EqualsTransformedBy<multiplyAccumulate>          (srcA, srcB));
    requireInPlaceResult ([&] (auto& x) { x = x - x * splitB; },                    vctr::EqualsTransformedBy<multiplySubtract>            (srcA, srcB));
    requireInPlaceResult ([&] (auto& x) { x = x * x; },                             vctr::EqualsTransformedBy<square>                      (srcA));
    requireInPlaceResult ([&] (auto& x) { x = x * Complex (2, -1); },               vctr::EqualsTransformedBy<multiplication>              (srcA, Complex (2, -1)));
    requireInPlaceResult ([&] (auto& x) { x = vctr::conjugate << x; },              vctr::EqualsTransformedBy<conjugate>                   (srcA));
    // clang-format on

    // Through a span viewing the destination
    auto x = splitA;
    vctr::SplitComplexSpan<TestType> xSpan (x);
    xSpan = xSpan + x * splitB;
    REQUIRE_THAT (interleaved (x), vctr::EqualsTransformedBy<multiplyAccumulate> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));
}

TEMPLATE_TEST_CASE ("SplitComplex Compound Assignment Operators", "[VCTR][SplitComplex][Expressions]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    const auto realScalar = TestType (-2.5);
    const auto complexScalar = Complex (TestType (1.5), TestType (-2));

    // Applies a compound assignment to a copy of splitA and checks the result
    const auto requireCompoundResult = [&] (auto&& compoundAssign, auto matcher) {
        auto x = splitA;
        compoundAssign (x);
        REQUIRE_THAT (interleaved (x), std::move (matcher).withEpsilon().withMargin (margin<TestType>));
    };

    // clang-format off
    requireCompoundResult ([&] (auto& x) { x *= splitB; },        vctr::EqualsTransformedBy<multiplication> (srcA, srcB));
    requireCompoundResult ([&] (auto& x) { x *= realScalar; },    vctr::EqualsTransformedBy<multiplication> (srcA, Complex (realScalar)));
    requireCompoundResult ([&] (auto& x) { x *= complexScalar; }, vctr::EqualsTransformedBy<multiplication> (srcA, complexScalar));

    requireCompoundResult ([&] (auto& x) { x /= splitB; },        vctr::EqualsTransformedBy<division>       (srcA, srcB));
    requireCompoundResult ([&] (auto& x) { x /= realScalar; },    vctr::EqualsTransformedBy<division>       (srcA, Complex (realScalar)));
    requireCompoundResult ([&] (auto& x) { x /= complexScalar; }, vctr::EqualsTransformedBy<division>       (srcA, complexScalar));

    requireCompoundResult ([&] (auto& x) { x += splitB; },        vctr::EqualsTransformedBy<addition>       (srcA, srcB));
    requireCompoundResult ([&] (auto& x) { x += realScalar; },    vctr::EqualsTransformedBy<addition>       (srcA, Complex (realScalar)));
    requireCompoundResult ([&] (auto& x) { x += complexScalar; }, vctr::EqualsTransformedBy<addition>       (srcA, complexScalar));

    requireCompoundResult ([&] (auto& x) { x -= splitB; },        vctr::EqualsTransformedBy<subtraction>    (srcA, srcB));
    requireCompoundResult ([&] (auto& x) { x -= realScalar; },    vctr::EqualsTransformedBy<subtraction>    (srcA, Complex (realScalar)));
    requireCompoundResult ([&] (auto& x) { x -= complexScalar; }, vctr::EqualsTransformedBy<subtraction>    (srcA, complexScalar));

    // Expressions as operands, including expressions that read this container
    requireCompoundResult ([&] (auto& x) { x += x * splitB; },    vctr::EqualsTransformedBy<multiplyAccumulate> (srcA, srcB));
    requireCompoundResult ([&] (auto& x) { x -= x * splitB; },    vctr::EqualsTransformedBy<multiplySubtract>   (srcA, srcB));
    requireCompoundResult ([&] (auto& x) { x *= x; },             vctr::EqualsTransformedBy<square>             (srcA));
    // clang-format on
}

TEMPLATE_TEST_CASE ("SplitComplex Compound Assignment Operators on Arrays and Spans", "[VCTR][SplitComplex][Expressions]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    // Array destination, span operand
    vctr::SplitComplexArray<TestType, 17> array (srcA);
    array *= vctr::SplitComplexSpan<const TestType> (splitB);
    REQUIRE_THAT (interleaved (array), vctr::EqualsTransformedBy<multiplication> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));

    // Span destination writes to the viewed container
    auto vector = splitA;
    vctr::SplitComplexSpan<TestType> span (vector);
    span += splitB;
    REQUIRE_THAT (interleaved (vector), vctr::EqualsTransformedBy<addition> (srcA, srcB).withEpsilon());

    // A const span can't be modified
    using ConstSpan = vctr::SplitComplexSpan<const TestType>;
    static_assert (! requires (ConstSpan& s) { s *= splitB; });
    static_assert (! requires (ConstSpan& s) { s /= Complex(); });
    static_assert (! requires (ConstSpan& s) { s += TestType(); });
    static_assert (! requires (ConstSpan& s) { s -= splitB; });
}

//==============================================================================
// Interleaved containers
//==============================================================================

TEMPLATE_TEST_CASE ("SplitComplex assignment to interleaved containers", "[VCTR][SplitComplex][Assignment]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    // A Vector is resized to fit
    vctr::Vector<Complex> vector;
    vector = splitA;
    REQUIRE_THAT (vector, vctr::Equals (srcA));

    const vctr::SplitComplexArray<TestType, 101> splitArray (srcB);
    vctr::Array<Complex, 101> array;
    array = splitArray;
    REQUIRE_THAT (array, vctr::Equals (srcB));

    // Assigning to a Span writes to the viewed elements
    vctr::Vector<Complex> viewed (101);
    vctr::Span<Complex> span (viewed);
    span = vctr::SplitComplexSpan<const TestType> (splitC);
    REQUIRE_THAT (viewed, vctr::Equals (srcC));

    // Only split complex containers with a matching value type can be assigned, and only to mutable elements
    using OtherReal = std::conditional_t<std::same_as<TestType, float>, double, float>;
    STATIC_REQUIRE (std::is_assignable_v<vctr::Vector<Complex>&, const vctr::SplitComplexVector<TestType>&>);
    STATIC_REQUIRE_FALSE (std::is_assignable_v<vctr::Vector<Complex>&, const vctr::SplitComplexVector<OtherReal>&>);
    STATIC_REQUIRE_FALSE (std::is_assignable_v<vctr::Vector<TestType>&, const vctr::SplitComplexVector<TestType>&>);
    STATIC_REQUIRE_FALSE (std::is_assignable_v<vctr::Span<const Complex>&, const vctr::SplitComplexVector<TestType>&>);
}

//==============================================================================
// Sub spans
//==============================================================================

namespace
{
/** Checks that span views the elements of source from startIdx to startIdx + span.size(). */
template <class SpanContainerType, class SourceContainerType>
void requireSubSpanOf (const vctr::SplitComplexBase<SpanContainerType>& span, const vctr::SplitComplexBase<SourceContainerType>& source, size_t startIdx)
{
    REQUIRE (span.real().data() == source.real().data() + startIdx);
    REQUIRE (span.imag().data() == source.imag().data() + startIdx);

    for (size_t i = 0; i < span.size(); ++i)
        REQUIRE (span.get (i) == source.get (startIdx + i));
}

/** Returns the extent of the containers a SplitComplexBase stores its parts in. */
template <class SplitComplex>
constexpr size_t splitComplexExtent = vctr::extentOf<typename SplitComplex::ContainerType>;
} // namespace

TEMPLATE_TEST_CASE ("SplitComplex subSpan", "[VCTR][SplitComplex][Span][subSpan]", float, double)
{
    using Complex = std::complex<TestType>;
    constexpr auto src = UnitTestValues<Complex>::template array<8, 0>();

    // The extent of the returned span follows the rules of the subSpan functions of the VCTR containers
    const auto checkAllSubSpans = [] <class Source> (Source& source) {
        constexpr auto staticIfSourceIsStatic = [] (size_t e) { return splitComplexExtent<Source> == std::dynamic_extent ? std::dynamic_extent : e; };

        auto fromStatic = source.template subSpan<2>();
        STATIC_REQUIRE (splitComplexExtent<decltype (fromStatic)> == staticIfSourceIsStatic (6));
        REQUIRE (fromStatic.size() == 6);
        requireSubSpanOf (fromStatic, source, 2);

        auto fromRuntime = source.subSpan (3);
        STATIC_REQUIRE (splitComplexExtent<decltype (fromRuntime)> == std::dynamic_extent);
        REQUIRE (fromRuntime.size() == 5);
        requireSubSpanOf (fromRuntime, source, 3);

        auto staticLength = source.template subSpan<1, 4>();
        STATIC_REQUIRE (splitComplexExtent<decltype (staticLength)> == 4);
        REQUIRE (staticLength.size() == 4);
        requireSubSpanOf (staticLength, source, 1);

        auto runtimeLength = source.subSpan (4, 3);
        STATIC_REQUIRE (splitComplexExtent<decltype (runtimeLength)> == std::dynamic_extent);
        REQUIRE (runtimeLength.size() == 3);
        requireSubSpanOf (runtimeLength, source, 4);

        // Writing through a sub span modifies the source
        runtimeLength.set (1, Complex (42, -42));
        REQUIRE (source.get (5) == Complex (42, -42));
    };

    SECTION ("SplitComplexVector")
    {
        vctr::SplitComplexVector<TestType> vector (src);
        checkAllSubSpans (vector);
    }

    SECTION ("SplitComplexArray")
    {
        vctr::SplitComplexArray<TestType, 8> array (src);
        STATIC_REQUIRE (splitComplexExtent<decltype (array)> == 8);
        checkAllSubSpans (array);
    }

    SECTION ("SplitComplexSpan")
    {
        vctr::SplitComplexVector<TestType> vector (src);
        vctr::SplitComplexSpan<TestType> span (vector);
        checkAllSubSpans (span);
    }

    SECTION ("SplitComplexSpan with static extent")
    {
        vctr::SplitComplexArray<TestType, 8> array (src);
        vctr::SplitComplexSpan<TestType, 8> span (array);
        STATIC_REQUIRE (splitComplexExtent<decltype (span)> == 8);
        checkAllSubSpans (span);
    }

    SECTION ("Constness")
    {
        vctr::SplitComplexVector<TestType> vector (src);
        vctr::SplitComplexSpan<TestType> span (vector);
        vctr::SplitComplexSpan<const TestType> constSpan (vector);

        // Sub spans of a const owning container and of a span with const elements are read-only, sub spans of a
        // const span with mutable elements are not, just like the subSpan functions of the VCTR containers
        STATIC_REQUIRE (decltype (vector.subSpan (1))::isMutable);
        STATIC_REQUIRE_FALSE (decltype (std::as_const (vector).subSpan (1))::isMutable);
        STATIC_REQUIRE_FALSE (decltype (std::as_const (vector).template subSpan<1, 2>())::isMutable);
        STATIC_REQUIRE (decltype (std::as_const (span).subSpan (1))::isMutable);
        STATIC_REQUIRE_FALSE (decltype (constSpan.subSpan (1, 2))::isMutable);

        requireSubSpanOf (std::as_const (vector).subSpan (1), vector, 1);
        requireSubSpanOf (constSpan.template subSpan<2>(), vector, 2);
    }

    SECTION ("Math on sub spans")
    {
        vctr::SplitComplexVector<TestType> vector (src);

        // Multiplies the second half by the first half
        auto secondHalf = vector.template subSpan<4>();
        secondHalf *= std::as_const (vector).template subSpan<0, 4>();

        requireApproxEqual (vector, vctr::Vector<Complex> (8, [&] (size_t i) { return i < 4 ? src[i] : src[i] * src[i - 4]; }));
    }
}

TEMPLATE_TEST_CASE ("SplitComplexSpan with static extent", "[VCTR][SplitComplex][Span]", float, double)
{
    using Complex = std::complex<TestType>;
    constexpr auto srcA = UnitTestValues<Complex>::template array<17, 0>();
    constexpr auto srcB = UnitTestValues<Complex>::template array<17, 1>();

    vctr::SplitComplexArray<TestType, 17> array (srcA);
    vctr::SplitComplexSpan<TestType, 17> span (array);

    STATIC_REQUIRE (splitComplexExtent<decltype (span)> == 17);
    STATIC_REQUIRE (vctr::extentOf<decltype (span.real())> == 17);
    REQUIRE (span.size() == 17);
    REQUIRE (span.real().data() == array.real().data());
    REQUIRE (span.imag().data() == array.imag().data());

    // A span can view two separate real valued containers
    vctr::Array<TestType, 2> re { TestType (1), TestType (2) };
    vctr::Array<TestType, 2> im { TestType (3), TestType (4) };
    vctr::SplitComplexSpan<TestType, 2> partsSpan (re, im);
    partsSpan.set (0, 10, 20);
    REQUIRE (re[0] == TestType (10));
    REQUIRE (im[0] == TestType (20));

    // It can also view a container with dynamic extent of matching size
    vctr::SplitComplexVector<TestType> vector (srcB);
    vctr::SplitComplexSpan<TestType, 17> spanOfVector (vector);
    REQUIRE (spanOfVector.real().data() == vector.real().data());

    // Assignment and math write through to the viewed elements
    span = spanOfVector;
    REQUIRE_THAT (interleaved (array), vctr::Equals (srcB));

    span = vctr::SplitComplexVector<TestType> (srcA) * spanOfVector;
    requireApproxEqual (array, vctr::Vector<Complex> (17, [&] (size_t i) { return srcA[i] * srcB[i]; }));

    span += spanOfVector;
    requireApproxEqual (array, vctr::Vector<Complex> (17, [&] (size_t i) { return srcA[i] * srcB[i] + srcB[i]; }));

    // Read-only span with static extent
    const vctr::SplitComplexSpan<const TestType, 17> constSpan (array);
    STATIC_REQUIRE_FALSE (decltype (constSpan)::isMutable);
    REQUIRE (constSpan.get (3) == array.get (3));

    // Owning containers can be created from it
    const vctr::SplitComplexVector<TestType> copy (constSpan);
    REQUIRE (copy == array);
    REQUIRE (copy.real().data() != array.real().data());
}

//==============================================================================
// Comparison and element access
//==============================================================================

TEMPLATE_TEST_CASE ("SplitComplex operator==", "[VCTR][SplitComplex][Comparison]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    const vctr::SplitComplexVector<TestType> equal (srcA);
    REQUIRE (splitA == equal);
    REQUIRE_FALSE (splitA != equal);
    REQUIRE (splitA != splitB);

    // Different container types holding the same values compare equal
    const vctr::SplitComplexArray<TestType, 17> array (srcA);
    const vctr::SplitComplexSpan<const TestType> span (array);
    const vctr::SplitComplexSpan<const TestType, 17> staticSpan (array);
    REQUIRE (splitA == array);
    REQUIRE (array == splitA);
    REQUIRE (span == splitA);
    REQUIRE (staticSpan == span);

    // A single differing real or imaginary part makes them unequal
    auto differentReal = splitA;
    differentReal.set (16, differentReal.get (16) + Complex (1, 0));
    REQUIRE (differentReal != splitA);

    auto differentImag = splitA;
    differentImag.set (0, differentImag.get (0) + Complex (0, 1));
    REQUIRE (differentImag != splitA);

    // Different sizes are never equal, even if one starts with the other
    REQUIRE (splitA.subSpan (0, 16) != splitA);
    REQUIRE (splitA.subSpan (0, 16) == equal.subSpan (0, 16));

    // Only containers with the same value type can be compared
    using OtherReal = std::conditional_t<std::same_as<TestType, float>, double, float>;
    STATIC_REQUIRE_FALSE (std::equality_comparable_with<vctr::SplitComplexVector<TestType>, vctr::SplitComplexVector<OtherReal>>);

    // Works at compile time
    static constexpr vctr::Array<TestType, 2> re { TestType (1), TestType (2) };
    static constexpr vctr::Array<TestType, 2> im { TestType (3), TestType (4) };
    static constexpr vctr::SplitComplexArray<TestType, 2> constexprA (re, im);
    static constexpr vctr::SplitComplexArray<TestType, 2> constexprB (re, re);
    STATIC_REQUIRE (constexprA == constexprA);
    STATIC_REQUIRE (constexprA != constexprB);
}

TEMPLATE_TEST_CASE ("SplitComplex get", "[VCTR][SplitComplex][MemberFunctions]", float, double)
{
    using Complex = std::complex<TestType>;

    vctr::SplitComplexVector<TestType> v (2);
    v.set (1, 3, 4);

    STATIC_REQUIRE (std::same_as<decltype (v.get (1)), Complex>);
    REQUIRE (v.get (0) == Complex (0, 0));
    REQUIRE (v.get (1) == Complex (3, 4));

    // There is no operator[], since assigning to the returned copy would have no effect
    STATIC_REQUIRE_FALSE (requires (vctr::SplitComplexVector<TestType> s) { s[0]; });
}
