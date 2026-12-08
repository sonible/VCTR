/*
  ==============================================================================
    DO NOT ALTER OR REMOVE COPYRIGHT NOTICES OR THIS FILE HEADER.

    Copyright 2026- by sonible GmbH.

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

// Tests for split-complex expressions that are not specific to a single operation. The operations themselves are tested
// next to their real valued equivalents, e.g. split-complex multiplication in Multiply.cpp.

namespace
{
template <std::floating_point T>
std::complex<T> multiplication (std::complex<T> a, std::complex<T> b) { return a * b; }

template <std::floating_point T>
T magnitude (std::complex<T> a) { return std::abs (a); }
} // namespace

TEMPLATE_TEST_CASE ("SplitComplex Math with mixed container types", "[VCTR][Expressions][SplitComplex]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    const vctr::SplitComplexArray<TestType, 17> arrayA (srcA);
    const vctr::SplitComplexSpan<const TestType> spanB (splitB);

    // Array and const span operands, vector destination
    const vctr::SplitComplexVector<TestType> product = arrayA * spanB;
    REQUIRE_THAT (interleaved (product), vctr::EqualsTransformedBy<multiplication> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));

    // Const span operands, span destination
    vctr::SplitComplexVector<TestType> target (srcA.size());
    vctr::SplitComplexSpan<TestType> targetSpan (target);
    targetSpan = vctr::SplitComplexSpan<const TestType> (splitA) * spanB;
    REQUIRE_THAT (interleaved (target), vctr::EqualsTransformedBy<multiplication> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));

    // Vector operands, array destination
    vctr::SplitComplexArray<TestType, 17> arrayDestination;
    arrayDestination = splitA * splitB;
    REQUIRE_THAT (interleaved (arrayDestination), vctr::EqualsTransformedBy<multiplication> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));
}

/*  These tests combine several split-complex expressions in a single line. The operands and destinations are a mix of
    SplitComplexVector, SplitComplexArray, SplitComplexSpan and SplitComplexSpan<const T>, to make sure that expressions
    built from different container types can be nested and assigned to any container type.
 */
TEMPLATE_TEST_CASE ("SplitComplex Expression Chains", "[VCTR][Expressions][SplitComplex]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    // The four operands, each one held by a different container type
    const vctr::SplitComplexVector<TestType> a (srcA);
    const vctr::SplitComplexArray<TestType, 17> b (srcB);
    auto dData = splitD;
    vctr::SplitComplexSpan<TestType> d (dData);
    const vctr::SplitComplexSpan<const TestType> c (splitC);

    SECTION ("a + b * c - d into a SplitComplexVector")
    {
        vctr::SplitComplexVector<TestType> e (srcA.size());
        e = a + b * c - d;
        requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a + b * c - d; });
    }

    SECTION ("a + b * c - d into a SplitComplexArray")
    {
        vctr::SplitComplexArray<TestType, 17> e;
        e = a + b * c - d;
        requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a + b * c - d; });
    }

    SECTION ("a + b * c - d into a SplitComplexSpan")
    {
        vctr::SplitComplexVector<TestType> eData (srcA.size());
        vctr::SplitComplexSpan<TestType> e (eData);
        e = a + b * c - d;
        requireChainResult (eData, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a + b * c - d; });
    }

    SECTION ("Constructing from a chain deduces a SplitComplexVector")
    {
        vctr::SplitComplexBase e = a + b * c - d;
        static_assert (std::same_as<decltype (e), vctr::SplitComplexVector<TestType>>);
        requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a + b * c - d; });

        const vctr::SplitComplexArray<TestType, 17> eArray = d * c - b / a;
        requireChainResult (eArray, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return d * c - b / a; });
    }

    SECTION ("Permutations of operators and operand types")
    {
        vctr::SplitComplexVector<TestType> e (srcA.size());

        // clang-format off
        e = d - c * b + a;   requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return d - c * b + a; });
        e = a * b + c * d;   requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a * b + c * d; });
        e = a * b * c * d;   requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a * b * c * d; });
        e = (a + b) * (c - d); requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return (a + b) * (c - d); });
        e = (a - b) / (c + d); requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return (a - b) / (c + d); });
        e = a / b + c / d;   requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a / b + c / d; });
        // clang-format on
    }

    SECTION ("Chains with scalars and free functions")
    {
        const auto realScalar = TestType (0.5);
        const auto complexScalar = Complex (TestType (2), TestType (-1));

        vctr::SplitComplexVector<TestType> e (srcA.size());

        e = a * complexScalar + b * realScalar - c;
        requireChainResult (e, srcA, srcB, srcC, srcD, [&] (auto a, auto b, auto c, auto) { return a * complexScalar + b * realScalar - c; });

        e = (a + b) / complexScalar - d / realScalar;
        requireChainResult (e, srcA, srcB, srcC, srcD, [&] (auto a, auto b, auto, auto d) { return (a + b) / complexScalar - d / realScalar; });

        e = vctr::multiplyConjugate (a + b, c) - d;
        requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return (a + b) * conjugateOf (c) - d; });

        e = (vctr::conjugate << (a * b)) + c;
        requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto) { return conjugateOf (a * b) + c; });

        // Reducing a chain to a real valued vector
        const vctr::Vector<TestType> magnitudes = vctr::abs << (a * b - c);
        const auto expected = expectedChainResult (srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto) { return a * b - c; });
        const vctr::Vector<TestType> expectedMagnitudes (expected.size(), [&] (size_t i) { return std::abs (expected[i]); });
        REQUIRE_THAT (magnitudes, vctr::Equals (expectedMagnitudes).withEpsilon (vctr::detail::defaultEpsilon<TestType>).withMargin (margin<TestType>));
    }

    SECTION ("Chains that read the destination")
    {
        auto e = a;
        e = e * b + c * e - d;
        requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a * b + c * a - d; });

        // Through a span viewing the destination
        d = d * a - b * d + c;
        requireChainResult (dData, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return d * a - b * d + c; });
    }

    SECTION ("Compound assignment with chains")
    {
        auto e = a;
        e += b * c - d;
        requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a + (b * c - d); });

        auto f = a;
        f *= (b + c) * d;
        requireChainResult (f, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a * ((b + c) * d); });
    }
}

TEMPLATE_TEST_CASE ("SplitComplex Expression Chains on larger containers", "[VCTR][Expressions][SplitComplex]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail evaluate the chain
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    vctr::SplitComplexVector<TestType> e (srcA.size());
    e = splitA + splitB * splitC - splitD;
    requireChainResult (e, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return a + b * c - d; });

    vctr::SplitComplexBase f = (splitA - splitB) / (splitC + splitD) * splitA;
    requireChainResult (f, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto d) { return (a - b) / (c + d) * a; });
}

TEMPLATE_TEST_CASE ("SplitComplex expression properties", "[VCTR][Expressions][SplitComplex]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    using Product = decltype (splitA * splitB);

    // Split-complex expressions are not real valued expressions and don't give access to the real or imaginary parts
    STATIC_REQUIRE (vctr::is::splitComplexExpression<Product>);
    STATIC_REQUIRE_FALSE (vctr::is::expression<Product>);
    STATIC_REQUIRE_FALSE (vctr::is::splitComplexExpression<vctr::SplitComplexVector<TestType>>);
    STATIC_REQUIRE_FALSE (requires (Product p) { p.real(); });
    STATIC_REQUIRE_FALSE (requires (Product p) { p.imag(); });

    // Complex to real valued expressions are ordinary expressions
    STATIC_REQUIRE (vctr::is::expression<decltype (vctr::abs << splitA)>);

    // The extent is derived from the operands
    const vctr::SplitComplexArray<TestType, 17> array (srcA);
    STATIC_REQUIRE (vctr::extentOf<decltype (array * splitB)> == 17);
    STATIC_REQUIRE (vctr::extentOf<Product> == std::dynamic_extent);

    // Expressions hold their sources by value, so building sub-expressions in local variables is safe
    const auto buildChain = [&]
    {
        const auto localProduct = splitA * splitB;
        return localProduct + splitC;
    };

    const vctr::SplitComplexVector<TestType> chain = buildChain();
    requireChainResult (chain, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto) { return a * b + c; });
}

TEMPLATE_TEST_CASE ("SplitComplex expressions at compile time", "[VCTR][Expressions][SplitComplex]", float, double)
{
    using Complex = std::complex<TestType>;

    static constexpr vctr::Array<TestType, 2> re { TestType (1), TestType (-2) };
    static constexpr vctr::Array<TestType, 2> im { TestType (3), TestType (4) };

    constexpr auto result = []
    {
        const vctr::SplitComplexArray<TestType, 2> a (re, im);
        const vctr::SplitComplexArray<TestType, 2> b (im, re);
        vctr::SplitComplexArray<TestType, 2> r (re, re);

        r += a * b;
        r = r / b - (vctr::conjugate << a);
        return r.get (1);
    }();

    // Element 1: a = -2 + 4i, b = 4 - 2i, r = -2 - 2i
    constexpr auto a = Complex (-2, 4);
    constexpr auto b = Complex (4, -2);
    const auto expected = (Complex (-2, -2) + a * b) / b - std::conj (a);

    REQUIRE (result.real() == Catch::Approx (expected.real()));
    REQUIRE (result.imag() == Catch::Approx (expected.imag()));
}

TEMPLATE_TEST_CASE ("SplitComplex expressions own temporary containers", "[VCTR][Expressions][SplitComplex]", float, double)
{
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (17)

    const auto temporaryVector = [&] { return vctr::SplitComplexVector<TestType> (srcA); };
    const auto temporaryArray = [&] { return vctr::SplitComplexArray<TestType, 17> (srcA); };

    // Overwrites memory that the freed temporaries might have used, so that reading it through a dangling pointer gives
    // wrong results
    const auto clobberFreedMemory = [&]
    {
        for (int i = 0; i < 4; ++i)
        {
            vctr::SplitComplexVector<TestType> garbage (srcA.size());
            garbage.fill (Complex (TestType (-1234), TestType (5678)));
        }
    };

    SECTION ("Temporary vector operand")
    {
        auto product = temporaryVector() * splitB;
        clobberFreedMemory();

        const vctr::SplitComplexVector<TestType> result = product;
        REQUIRE_THAT (interleaved (result), vctr::EqualsTransformedBy<multiplication> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));
    }

    SECTION ("Temporary array operand, moved expression")
    {
        auto product = temporaryArray() * splitB;
        auto moved = std::move (product);
        clobberFreedMemory();

        const vctr::SplitComplexVector<TestType> result = moved;
        REQUIRE_THAT (interleaved (result), vctr::EqualsTransformedBy<multiplication> (srcA, srcB).withEpsilon().withMargin (margin<TestType>));
    }

    SECTION ("Temporary vector passed to the expression chain builder")
    {
        auto magnitudes = vctr::abs << temporaryVector();
        clobberFreedMemory();

        const vctr::Vector<TestType> result = magnitudes;
        REQUIRE_THAT (result, vctr::EqualsTransformedBy<magnitude<TestType>> (srcA).withEpsilon());
    }

    SECTION ("Compound assignment moves the sources of a temporary product")
    {
        auto x = splitC;
        auto product = temporaryVector() * splitB;
        x += std::move (product);

        requireChainResult (x, srcA, srcB, srcC, srcD, [] (auto a, auto b, auto c, auto) { return c + a * b; });

        // The owned container was moved into the fused expression instead of being copied
        REQUIRE (product.size() == 0);
    }
}
