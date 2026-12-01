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

namespace vctr::expressions
{

template <size_t extent, class SrcType>
requires is::realNumber<ValueType<SrcType>>
class Log10 : ExpressionTemplateBase
{
    using SrcValueType = ValueType<SrcType>;

public:
    using value_type = std::conditional_t<is::intNumber<SrcValueType>, float, SrcValueType>;

    VCTR_COMMON_UNARY_EXPRESSION_MEMBERS (Log10, src)

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
#if VCTR_USE_GCEM
        if (std::is_constant_evaluated())
            return value_type (gcem::log10 (src[i]));
#endif

        return value_type (std::log10 (src[i]));
    }

    //==============================================================================
    // Platform Vector Operation Implementation
    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForAccelerateRealFloatVectorOp<SrcType, value_type, detail::dontPreferIfIppAndAccelerateAreAvailable> && is::realFloatNumber<SrcValueType>
    {
        Expression::Accelerate::log10 (src.evalNextVectorOpInExpressionChain (dst), dst, sizeToInt (size()));
        return dst;
    }

    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForAccelerateRealIntToFloatVectorOp<SrcType, value_type, detail::preferIfIppAndAccelerateAreAvailable> && is::int32Number<SrcValueType>
    {
        auto s = size();

        Expression::Accelerate::intToFloat (src.evalNextVectorOpInExpressionChain (reinterpret_cast<SrcValueType*> (dst)), dst, s);
        Expression::Accelerate::log10 (dst, dst, sizeToInt (s));

        return dst;
    }

    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForIppRealOrComplexFloatVectorOp<SrcType, value_type, detail::preferIfIppAndAccelerateAreAvailable>
    {
        Expression::IPP::log10 (src.evalNextVectorOpInExpressionChain (dst), dst, sizeToInt (size()));
        return dst;
    }

    //==============================================================================
    // SIMD Implementation, based on vendor vector math libraries (Apple vForce, MSVC SVML)
    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_UNARY_EXPRESSION_MEMBER_FUNCTIONS

    VCTR_FORCEDINLINE NeonRegister<value_type> getNeon (size_t i) const
    requires archARM && platformApple && has::getNeon<SrcType> && std::same_as<float, SrcValueType>
    {
        return Expression::Neon::log10 (src.getNeon (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires archX64 && hasSVML && has::getAVX<SrcType> && is::realFloatNumber<SrcValueType>
    {
        return Expression::AVX::log10 (src.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires is::suitableForVfpOrSvmlSSERegisterFunction<value_type> && has::getSSE<SrcType> && is::realFloatNumber<SrcValueType>
    {
        return Expression::SSE::log10 (src.getSSE (i));
    }
};

} // namespace vctr::expressions

namespace vctr
{

/** Computes the logarithm to the base of ten of the source values.

    @ingroup Expressions
 */
constexpr inline ExpressionChainBuilder<expressions::Log10> log10;

} // namespace vctr
