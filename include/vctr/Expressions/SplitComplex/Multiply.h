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

namespace vctr::expressions
{
//==============================================================================
/** Multiplies two split-complex sources. */
template <size_t extent, class SrcAType, class SrcBType>
class SplitComplexMultiply : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcAType>;

    VCTR_COMMON_BINARY_SPLIT_COMPLEX_EXPRESSION_MEMBERS (SplitComplexMultiply, srcA, srcB)

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return SplitComplexOps::mul (srcA[i], srcB[i]); }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_BINARY_EXPRESSION_MEMBER_FUNCTIONS (srcA, srcB)

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcAType> && has::getAVX<SrcBType>)
    {
        return SplitComplexOps::mul (srcA.getAVX (i), srcB.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcAType> && has::getSSE<SrcBType>)
    {
        return SplitComplexOps::mul (srcA.getSSE (i), srcB.getSSE (i));
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcAType> && has::getNeon<SrcBType>)
    {
        return SplitComplexOps::mul (srcA.getNeon (i), srcB.getNeon (i));
    }

    //==============================================================================
    /** Returns an expression that computes acc + this product as a fused multiply-accumulate operation.

        Used by the compound assignment operators of SplitComplexBase. This copies the sources of the product, use the
        rvalue overload to move them instead.
     */
    template <is::anySplitComplexVectorOrExpression Acc>
    constexpr auto addedTo (Acc&& acc) const&
    {
        return makeFused<SplitComplexMultiplyAccumulate> (std::forward<Acc> (acc), srcA, srcB);
    }

    /** Returns an expression that computes acc + this product as a fused multiply-accumulate operation.

        Used by the compound assignment operators of SplitComplexBase. The sources of the product are moved into the
        returned expression.
     */
    template <is::anySplitComplexVectorOrExpression Acc>
    constexpr auto addedTo (Acc&& acc) &&
    {
        return makeFused<SplitComplexMultiplyAccumulate> (std::forward<Acc> (acc), std::move (srcA), std::move (srcB));
    }

    /** Returns an expression that computes acc - this product as a fused multiply-subtract operation.

        Used by the compound assignment operators of SplitComplexBase. This copies the sources of the product, use the
        rvalue overload to move them instead.
     */
    template <is::anySplitComplexVectorOrExpression Acc>
    constexpr auto subtractedFrom (Acc&& acc) const&
    {
        return makeFused<SplitComplexMultiplySubtract> (std::forward<Acc> (acc), srcA, srcB);
    }

    /** Returns an expression that computes acc - this product as a fused multiply-subtract operation.

        Used by the compound assignment operators of SplitComplexBase. The sources of the product are moved into the
        returned expression.
     */
    template <is::anySplitComplexVectorOrExpression Acc>
    constexpr auto subtractedFrom (Acc&& acc) &&
    {
        return makeFused<SplitComplexMultiplySubtract> (std::forward<Acc> (acc), std::move (srcA), std::move (srcB));
    }

private:
    template <template <size_t, class...> class FusedExpression, class Acc, class SrcA, class SrcB>
    static constexpr auto makeFused (Acc&& acc, SrcA&& a, SrcB&& b)
    {
        VCTR_ASSERT (acc.size() == a.size());
        constexpr auto commonExtent = getCommonExtent<Acc, SplitComplexMultiply>();
        using AccType = ::vctr::detail::SplitComplexOperandType<Acc>;
        return FusedExpression<commonExtent, AccType, SrcAType, SrcBType> (::vctr::detail::makeSplitComplexOperand (std::forward<Acc> (acc)), std::forward<SrcA> (a), std::forward<SrcB> (b));
    }
};

//==============================================================================
/** Multiplies split-complex source a with the complex conjugate of split-complex source b. */
template <size_t extent, class SrcAType, class SrcBType>
class SplitComplexMultiplyConjugate : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcAType>;

    VCTR_COMMON_BINARY_SPLIT_COMPLEX_EXPRESSION_MEMBERS (SplitComplexMultiplyConjugate, srcA, srcB)

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return SplitComplexOps::mulConj (srcA[i], srcB[i]); }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_BINARY_EXPRESSION_MEMBER_FUNCTIONS (srcA, srcB)

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcAType> && has::getAVX<SrcBType>)
    {
        return SplitComplexOps::mulConj (srcA.getAVX (i), srcB.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcAType> && has::getSSE<SrcBType>)
    {
        return SplitComplexOps::mulConj (srcA.getSSE (i), srcB.getSSE (i));
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcAType> && has::getNeon<SrcBType>)
    {
        return SplitComplexOps::mulConj (srcA.getNeon (i), srcB.getNeon (i));
    }
};

//==============================================================================
/** Multiplies a split-complex source with a real single value. */
template <size_t extent, class SrcType>
class SplitComplexMultiplyByReal : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcType>;

    VCTR_COMMON_BINARY_SINGLE_SPLIT_COMPLEX_EXPRESSION_MEMBERS (SplitComplexMultiplyByReal, src, single, value_type)

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return SplitComplexOps::scale (src[i], single); }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_UNARY_EXPRESSION_MEMBER_FUNCTIONS

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcType>)
    {
        return SplitComplexOps::scale (src.getAVX (i), AVXRegister<value_type>::broadcast (single));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcType>)
    {
        return SplitComplexOps::scale (src.getSSE (i), SSERegister<value_type>::broadcast (single));
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcType>)
    {
        return SplitComplexOps::scale (src.getNeon (i), NeonRegister<value_type>::broadcast (single));
    }
};

//==============================================================================
/** Multiplies a split-complex source with a complex single value. */
template <size_t extent, class SrcType>
class SplitComplexMultiplyByComplex : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcType>;

    VCTR_COMMON_BINARY_SINGLE_SPLIT_COMPLEX_EXPRESSION_MEMBERS (SplitComplexMultiplyByComplex, src, single, std::complex<value_type>)

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return SplitComplexOps::mul (src[i], single); }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_UNARY_EXPRESSION_MEMBER_FUNCTIONS

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcType>)
    {
        using R = AVXRegister<value_type>;
        return SplitComplexOps::mul (src.getAVX (i), { R::broadcast (single.real()), R::broadcast (single.imag()) });
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcType>)
    {
        using R = SSERegister<value_type>;
        return SplitComplexOps::mul (src.getSSE (i), { R::broadcast (single.real()), R::broadcast (single.imag()) });
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcType>)
    {
        using R = NeonRegister<value_type>;
        return SplitComplexOps::mul (src.getNeon (i), { R::broadcast (single.real()), R::broadcast (single.imag()) });
    }
};
} // namespace vctr::expressions

namespace vctr
{
/** Returns an expression that multiplies split-complex vector or expression a with split-complex vector or expression b.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcAType, is::anySplitComplexVectorOrExpression SrcBType>
requires std::same_as<ValueType<SrcAType>, ValueType<SrcBType>>
constexpr auto operator* (SrcAType&& a, SrcBType&& b)
{
    assertCommonSize (a, b);
    return ::vctr::detail::makeSplitComplexExpressionFromOperands<expressions::SplitComplexMultiply> (std::forward<SrcAType> (a), std::forward<SrcBType> (b));
}

/** Returns an expression that multiplies split-complex source a by the complex conjugate of source b.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcAType, is::anySplitComplexVectorOrExpression SrcBType>
requires std::same_as<ValueType<SrcAType>, ValueType<SrcBType>>
constexpr auto multiplyConjugate (SrcAType&& a, SrcBType&& b)
{
    assertCommonSize (a, b);
    return ::vctr::detail::makeSplitComplexExpressionFromOperands<expressions::SplitComplexMultiplyConjugate> (std::forward<SrcAType> (a), std::forward<SrcBType> (b));
}

/** Returns an expression that multiplies each value in a split-complex source by a real scalar.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcType>
constexpr auto operator* (SrcType&& src, typename std::remove_cvref_t<SrcType>::value_type single)
{
    return ::vctr::detail::makeSplitComplexExpressionFromSingleAndOperand<expressions::SplitComplexMultiplyByReal> (single, std::forward<SrcType> (src));
}

/** Returns an expression that multiplies each value in a split-complex source by a complex scalar.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcType>
constexpr auto operator* (SrcType&& src, std::complex<typename std::remove_cvref_t<SrcType>::value_type> single)
{
    return ::vctr::detail::makeSplitComplexExpressionFromSingleAndOperand<expressions::SplitComplexMultiplyByComplex> (single, std::forward<SrcType> (src));
}
} // namespace vctr
