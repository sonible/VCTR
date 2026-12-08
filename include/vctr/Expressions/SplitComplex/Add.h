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
/** Adds two split-complex sources. */
template <size_t extent, class SrcAType, class SrcBType>
class SplitComplexAdd : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcAType>;

    VCTR_COMMON_BINARY_SPLIT_COMPLEX_EXPRESSION_MEMBERS (SplitComplexAdd, srcA, srcB)

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return SplitComplexOps::add (srcA[i], srcB[i]); }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_BINARY_EXPRESSION_MEMBER_FUNCTIONS (srcA, srcB)

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcAType> && has::getAVX<SrcBType>)
    {
        return SplitComplexOps::add (srcA.getAVX (i), srcB.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcAType> && has::getSSE<SrcBType>)
    {
        return SplitComplexOps::add (srcA.getSSE (i), srcB.getSSE (i));
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcAType> && has::getNeon<SrcBType>)
    {
        return SplitComplexOps::add (srcA.getNeon (i), srcB.getNeon (i));
    }
};

//==============================================================================
/** Subtracts split-complex source b from split-complex source a. */
template <size_t extent, class SrcAType, class SrcBType>
class SplitComplexSubtract : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcAType>;

    VCTR_COMMON_BINARY_SPLIT_COMPLEX_EXPRESSION_MEMBERS (SplitComplexSubtract, srcA, srcB)

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return SplitComplexOps::sub (srcA[i], srcB[i]); }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_BINARY_EXPRESSION_MEMBER_FUNCTIONS (srcA, srcB)

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcAType> && has::getAVX<SrcBType>)
    {
        return SplitComplexOps::sub (srcA.getAVX (i), srcB.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcAType> && has::getSSE<SrcBType>)
    {
        return SplitComplexOps::sub (srcA.getSSE (i), srcB.getSSE (i));
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcAType> && has::getNeon<SrcBType>)
    {
        return SplitComplexOps::sub (srcA.getNeon (i), srcB.getNeon (i));
    }
};

//==============================================================================
/** Adds a complex single value to a split-complex source. */
template <size_t extent, class SrcType>
class SplitComplexAddSingle : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcType>;

    VCTR_COMMON_BINARY_SINGLE_SPLIT_COMPLEX_EXPRESSION_MEMBERS (SplitComplexAddSingle, src, single, std::complex<value_type>)

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return SplitComplexOps::add (src[i], single); }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_UNARY_EXPRESSION_MEMBER_FUNCTIONS

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcType>)
    {
        using R = AVXRegister<value_type>;
        return SplitComplexOps::add (src.getAVX (i), { R::broadcast (single.real()), R::broadcast (single.imag()) });
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcType>)
    {
        using R = SSERegister<value_type>;
        return SplitComplexOps::add (src.getSSE (i), { R::broadcast (single.real()), R::broadcast (single.imag()) });
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcType>)
    {
        using R = NeonRegister<value_type>;
        return SplitComplexOps::add (src.getNeon (i), { R::broadcast (single.real()), R::broadcast (single.imag()) });
    }
};
} // namespace vctr::expressions

namespace vctr
{
/** Returns an expression that adds two split-complex vector or expression sources.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcAType, is::anySplitComplexVectorOrExpression SrcBType>
requires std::same_as<ValueType<SrcAType>, ValueType<SrcBType>>
constexpr auto operator+ (SrcAType&& a, SrcBType&& b)
{
    assertCommonSize (a, b);
    return ::vctr::detail::makeSplitComplexExpressionFromOperands<expressions::SplitComplexAdd> (std::forward<SrcAType> (a), std::forward<SrcBType> (b));
}

/** Returns an expression that subtracts split-complex vector or expression b from split-complex vector or expression a.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcAType, is::anySplitComplexVectorOrExpression SrcBType>
requires std::same_as<ValueType<SrcAType>, ValueType<SrcBType>>
constexpr auto operator- (SrcAType&& a, SrcBType&& b)
{
    assertCommonSize (a, b);
    return ::vctr::detail::makeSplitComplexExpressionFromOperands<expressions::SplitComplexSubtract> (std::forward<SrcAType> (a), std::forward<SrcBType> (b));
}

/** Returns an expression that adds a complex scalar to each value in a split-complex source.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcType>
constexpr auto operator+ (SrcType&& src, std::complex<typename std::remove_cvref_t<SrcType>::value_type> single)
{
    return ::vctr::detail::makeSplitComplexExpressionFromSingleAndOperand<expressions::SplitComplexAddSingle> (single, std::forward<SrcType> (src));
}

/** Returns an expression that subtracts a complex scalar from each value in a split-complex source.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcType>
constexpr auto operator- (SrcType&& src, std::complex<typename std::remove_cvref_t<SrcType>::value_type> single)
{
    return ::vctr::detail::makeSplitComplexExpressionFromSingleAndOperand<expressions::SplitComplexAddSingle> (-single, std::forward<SrcType> (src));
}
} // namespace vctr
