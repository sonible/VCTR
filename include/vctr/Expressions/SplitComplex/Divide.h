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
/** Divides split-complex source a by split-complex source b.

    Computes a * conj (b) / |b|². Both parts are divided by |b|² instead of multiplied with its reciprocal, which would
    overflow for small values of |b|².
 */
template <size_t extent, class SrcAType, class SrcBType>
class SplitComplexDivide : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcAType>;

    VCTR_COMMON_BINARY_SPLIT_COMPLEX_EXPRESSION_MEMBERS (SplitComplexDivide, srcA, srcB)

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return SplitComplexOps::div (srcA[i], srcB[i]); }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_BINARY_EXPRESSION_MEMBER_FUNCTIONS (srcA, srcB)

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcAType> && has::getAVX<SrcBType>)
    {
        return SplitComplexOps::div (srcA.getAVX (i), srcB.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcAType> && has::getSSE<SrcBType>)
    {
        return SplitComplexOps::div (srcA.getSSE (i), srcB.getSSE (i));
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcAType> && has::getNeon<SrcBType>)
    {
        return SplitComplexOps::div (srcA.getNeon (i), srcB.getNeon (i));
    }
};

//==============================================================================
/** Divides a split-complex source by a real single value.

    Like the real valued division by a single value, both parts are divided instead of multiplied with the reciprocal
    of the single value, which would overflow for small values.
 */
template <size_t extent, class SrcType>
class SplitComplexDivideByReal : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcType>;

    VCTR_COMMON_BINARY_SINGLE_SPLIT_COMPLEX_EXPRESSION_MEMBERS (SplitComplexDivideByReal, src, single, value_type)

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return SplitComplexOps::divByReal (src[i], single); }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_UNARY_EXPRESSION_MEMBER_FUNCTIONS

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcType>)
    {
        return SplitComplexOps::divByReal (src.getAVX (i), AVXRegister<value_type>::broadcast (single));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcType>)
    {
        return SplitComplexOps::divByReal (src.getSSE (i), SSERegister<value_type>::broadcast (single));
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcType>)
    {
        return SplitComplexOps::divByReal (src.getNeon (i), NeonRegister<value_type>::broadcast (single));
    }
};
} // namespace vctr::expressions

namespace vctr
{
/** Returns an expression that divides split-complex source a by split-complex source b.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcAType, is::anySplitComplexVectorOrExpression SrcBType>
requires std::same_as<ValueType<SrcAType>, ValueType<SrcBType>>
constexpr auto operator/ (SrcAType&& a, SrcBType&& b)
{
    assertCommonSize (a, b);
    return ::vctr::detail::makeSplitComplexExpressionFromOperands<expressions::SplitComplexDivide> (std::forward<SrcAType> (a), std::forward<SrcBType> (b));
}

/** Returns an expression that divides each value in a split-complex source by a real scalar.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcType>
constexpr auto operator/ (SrcType&& src, typename std::remove_cvref_t<SrcType>::value_type single)
{
    return ::vctr::detail::makeSplitComplexExpressionFromSingleAndOperand<expressions::SplitComplexDivideByReal> (single, std::forward<SrcType> (src));
}

/** Returns an expression that divides each value in a split-complex source by a complex scalar.

    The reciprocal of the scalar is computed once, so this is evaluated as a multiplication by a complex scalar. The
    reciprocal is computed as conj (single) / |single|², which stays finite as long as |single|² is not zero.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcType>
constexpr auto operator/ (SrcType&& src, std::complex<typename std::remove_cvref_t<SrcType>::value_type> single)
{
    return std::forward<SrcType> (src) * (std::conj (single) / std::norm (single));
}
} // namespace vctr
