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
T getRealPart (std::complex<T> src) { return src.real(); }

template <std::floating_point T>
T getImagPart (std::complex<T> src) { return src.imag(); }

TEMPLATE_PRODUCT_TEST_CASE ("Real", "[VCTR][Expressions][Complex][real]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const vctr::Vector real = filter << vctr::real << srcA;
    const vctr::Vector realU = filter << vctr::real << srcUnaligned;

    // std::is_arithmetic is not true for complex values, so this checks if the return type is always real valued, even for
    // complex input
    static_assert (std::is_arithmetic_v<typename decltype (real)::value_type>);
    static_assert (std::is_arithmetic_v<typename decltype (realU)::value_type>);

    REQUIRE_THAT (real, vctr::EqualsTransformedBy<getRealPart> (srcA));
    REQUIRE_THAT (realU, vctr::EqualsTransformedBy<getRealPart> (srcUnaligned));
}

TEMPLATE_PRODUCT_TEST_CASE ("Imag", "[VCTR][Expressions][Complex][imag]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (std::complex<float>, std::complex<double>) )
{
    VCTR_TEST_DEFINES (10)

    const vctr::Vector imag = filter << vctr::imag << srcA;
    const vctr::Vector imagU = filter << vctr::imag << srcUnaligned;

    // std::is_arithmetic is not true for complex values, so this checks if the return type is always real valued, even for
    // complex input
    static_assert (std::is_arithmetic_v<typename decltype (imag)::value_type>);
    static_assert (std::is_arithmetic_v<typename decltype (imagU)::value_type>);

    REQUIRE_THAT (imag, vctr::EqualsTransformedBy<getImagPart> (srcA));
    REQUIRE_THAT (imagU, vctr::EqualsTransformedBy<getImagPart> (srcUnaligned));
}

TEMPLATE_PRODUCT_TEST_CASE ("RealToComplex", "[VCTR][Expressions][Complex][realToComplex]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double) )
{
    VCTR_TEST_DEFINES (10)

    const vctr::Vector cplx = filter << vctr::realToComplex << srcA;
    const vctr::Vector cplxU = filter << vctr::realToComplex << srcUnaligned;
    
    static_assert (vctr::is::complexFloatNumber<typename decltype (cplx)::value_type>);
    static_assert (vctr::is::complexFloatNumber<typename decltype (cplxU)::value_type>);

    REQUIRE_THAT (srcA, vctr::EqualsTransformedBy<getRealPart> (cplx));
    REQUIRE_THAT (srcUnaligned, vctr::EqualsTransformedBy<getRealPart> (cplxU));

    REQUIRE (vctr::Vector (vctr::imag << cplx).allElementsEqual (ElementType (0)));
    REQUIRE (vctr::Vector (vctr::imag << cplxU).allElementsEqual (ElementType (0)));
}

TEMPLATE_PRODUCT_TEST_CASE ("RealImagToComplex", "[VCTR][Expressions][Complex][realImagToComplex]", (PlatformVectorOps, VCTR_NATIVE_SIMD), (float, double) )
{
    VCTR_TEST_DEFINES (10)

    const vctr::Span imagUnaligned = srcC.template subSpan<1>();

    const vctr::Vector cplx = filter << vctr::realImagToComplex (srcA, srcB);
    const vctr::Vector cplxU = filter << vctr::realImagToComplex (srcUnaligned, imagUnaligned);

    static_assert (vctr::is::complexFloatNumber<typename decltype (cplx)::value_type>);
    static_assert (vctr::is::complexFloatNumber<typename decltype (cplxU)::value_type>);

    REQUIRE_THAT (srcA, vctr::EqualsTransformedBy<getRealPart> (cplx));
    REQUIRE_THAT (srcB, vctr::EqualsTransformedBy<getImagPart> (cplx));

    REQUIRE_THAT (srcUnaligned, vctr::EqualsTransformedBy<getRealPart> (cplxU));
    REQUIRE_THAT (imagUnaligned, vctr::EqualsTransformedBy<getImagPart> (cplxU));

    // Array destination
    const vctr::Array cplxA = filter << vctr::realImagToComplex (srcA, srcB);

    REQUIRE_THAT (srcA, vctr::EqualsTransformedBy<getRealPart> (cplxA));
    REQUIRE_THAT (srcB, vctr::EqualsTransformedBy<getImagPart> (cplxA));

    [[maybe_unused]] static constexpr vctr::Array cplxConstexpr = filter << vctr::realImagToComplex (srcA, srcB);

    // Expression sources can't be passed to the platform vector op, so they take the element-wise path
    const vctr::Vector realE (srcA + srcC);
    const vctr::Vector imagE (vctr::abs << srcB);
    const vctr::Vector cplxE = filter << vctr::realImagToComplex (srcA + srcC, vctr::abs << srcB);

    REQUIRE_THAT (realE, vctr::EqualsTransformedBy<getRealPart> (cplxE));
    REQUIRE_THAT (imagE, vctr::EqualsTransformedBy<getImagPart> (cplxE));
}

TEMPLATE_TEST_CASE ("SplitComplex realImagToComplex", "[VCTR][Expressions][SplitComplex][realImagToComplex]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    // Containers convert back to exactly the values they were created from
    const vctr::Vector<Complex> fromVector = vctr::realImagToComplex (splitA);
    REQUIRE_THAT (fromVector, vctr::Equals (srcA));

    const vctr::SplitComplexArray<TestType, 101> array (srcB);
    const vctr::Vector<Complex> fromArray = vctr::realImagToComplex (array);
    REQUIRE_THAT (fromArray, vctr::Equals (srcB));

    const vctr::Array<Complex, 101> toArray = vctr::realImagToComplex (array);
    REQUIRE_THAT (toArray, vctr::Equals (srcB));

    const vctr::SplitComplexSpan<const TestType> span (splitC);
    const vctr::Vector<Complex> fromSpan = vctr::realImagToComplex (span);
    REQUIRE_THAT (fromSpan, vctr::Equals (srcC));

    // A temporary expression is evaluated straight into the interleaved destination
    const vctr::Vector<Complex> product = vctr::realImagToComplex (splitA * splitB);
    REQUIRE_THAT (product, vctr::EqualsMappedBy ([] (Complex a, Complex b) { return a * b; }, srcA, srcB).withEpsilon().withMargin (margin<TestType>));

    const auto sumExpression = splitA + splitB;
    const vctr::Vector<Complex> sum = vctr::realImagToComplex (sumExpression);
    REQUIRE_THAT (sum, vctr::EqualsMappedBy ([] (Complex a, Complex b) { return a + b; }, srcA, srcB).withEpsilon().withMargin (margin<TestType>));
}

TEMPLATE_TEST_CASE ("SplitComplex makeSplitComplexExpression", "[VCTR][Expressions][SplitComplex][makeSplitComplexExpression]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    const vctr::Vector<TestType> re (splitA.real());
    const vctr::Vector<TestType> im (splitA.imag());

    // Real valued containers
    const vctr::SplitComplexVector<TestType> fromContainers = vctr::makeSplitComplexExpression (re, im);
    REQUIRE_THAT (interleaved (fromContainers), vctr::Equals (srcA));

    // Real valued expressions, combined with a split-complex operand
    const vctr::SplitComplexVector<TestType> fromExpressions = vctr::makeSplitComplexExpression (re * TestType (2), vctr::abs << im) * splitB;
    requireApproxEqual (fromExpressions, vctr::Vector<Complex> (srcA.size(), [&] (size_t i) { return Complex (srcA[i].real() * 2, std::abs (srcA[i].imag())) * srcB[i]; }));
}

// See VectorStdPMRCompatibility.cpp for why checking the availability of <memory_resource> is not enough
#if __has_include (<memory_resource>) \
    && (! defined (__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__) \
        || __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ >= 140000)

#include <memory_resource>

namespace
{
/** Counts the allocations made through the default memory resource while it exists.

    Copying a container with a std::pmr::polymorphic_allocator allocates the copy through the default resource.
 */
class CountingDefaultResource : public std::pmr::memory_resource
{
public:
    CountingDefaultResource() : previous (std::pmr::set_default_resource (this)) {}
    ~CountingDefaultResource() override { std::pmr::set_default_resource (previous); }

    size_t numAllocations = 0;

private:
    void* do_allocate (size_t bytes, size_t alignment) override
    {
        ++numAllocations;
        return previous->allocate (bytes, alignment);
    }

    void do_deallocate (void* p, size_t bytes, size_t alignment) override { previous->deallocate (p, bytes, alignment); }

    bool do_is_equal (const std::pmr::memory_resource& other) const noexcept override { return this == &other; }

    std::pmr::memory_resource* previous;
};
} // namespace

TEMPLATE_TEST_CASE ("SplitComplex makeSplitComplexExpression with owned sources", "[VCTR][Expressions][SplitComplex][makeSplitComplexExpression]", float, double)
{
    // An odd size larger than any SIMD register, so that both the SIMD loop and the scalar tail are used
    VCTR_SPLIT_COMPLEX_TEST_DEFINES (101)

    vctr::Vector<TestType, std::pmr::polymorphic_allocator> re (srcA.size());
    vctr::Vector<TestType, std::pmr::polymorphic_allocator> im (srcA.size());

    for (size_t i = 0; i < srcA.size(); ++i)
    {
        re[i] = srcA[i].real();
        im[i] = srcA[i].imag();
    }

    // The expression owns the moved containers. Evaluating it must not copy them.
    const auto expression = vctr::makeSplitComplexExpression (std::move (re), std::move (im));
    vctr::SplitComplexVector<TestType> destination (srcA.size());

    size_t numAllocations = 0;
    {
        CountingDefaultResource counter;
        destination = expression;
        numAllocations = counter.numAllocations;
    }

    REQUIRE (numAllocations == 0);
    REQUIRE_THAT (interleaved (destination), vctr::Equals (srcA));
}
#endif
