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

namespace vctr::detail
{
/** Asserts that start, end and length of a map range are finite. */
template <class RangeType>
constexpr void assertFiniteMapRange ([[maybe_unused]] const RangeType& range)
{
    if (! std::is_constant_evaluated())
    {
        VCTR_ASSERT (std::isfinite (range.getStart()));
        VCTR_ASSERT (std::isfinite (range.getEnd()));
        VCTR_ASSERT (std::isfinite (range.getLength()));
    }
}
} // namespace vctr::detail

namespace vctr::expressions
{

template <size_t extent, class SrcType, is::rangeWithValueType<ValueType<SrcType>> RangeType>
requires is::realFloatNumber<ValueType<SrcType>>
class Map : ExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcType>;
    
    VCTR_COMMON_UNARY_EXPRESSION_MEMBERS (Map, src)

    constexpr void applyRuntimeArgs (RangeType newSrcRange, RangeType newDstRange)
    {
        detail::assertFiniteMapRange (newSrcRange);
        detail::assertFiniteMapRange (newDstRange);
        VCTR_ASSERT (newSrcRange.getLength() != value_type (0));

        srcRangeStartNegated = -newSrcRange.getStart();
        srcDstLenRatio = newDstRange.getLength() / newSrcRange.getLength();
        dstRangeStart = newDstRange.getStart();
    }

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
        return (src[i] + srcRangeStartNegated) * srcDstLenRatio + dstRangeStart;
    }

    //==============================================================================
    // Platform Vector Operation Implementation
    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForAccelerateRealFloatVectorOp<SrcType, value_type, detail::dontPreferIfIppAndAccelerateAreAvailable>
    {
        const auto s = size();

        Expression::Accelerate::add (src.evalNextVectorOpInExpressionChain (dst), srcRangeStartNegated, dst, s);
        Expression::Accelerate::mul (dst, srcDstLenRatio, dst, s);
        Expression::Accelerate::add (dst, dstRangeStart, dst, s);

        return dst;
    }

    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForIppRealFloatVectorOp<SrcType, value_type, detail::preferIfIppAndAccelerateAreAvailable>
    {
        const auto s = sizeToInt (size());

        Expression::IPP::add (src.evalNextVectorOpInExpressionChain (dst), srcRangeStartNegated, dst, s);
        Expression::IPP::mul (dst, srcDstLenRatio, dst, s);
        Expression::IPP::add (dst, dstRangeStart, dst, s);

        return dst;
    }

    //==============================================================================
    // SIMD Implementation
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") void prepareAVXEvaluation() const
    requires has::prepareAVXEvaluation<SrcType>
    {
        src.prepareAVXEvaluation();
        srcRangeStartNegatedSIMD.avx = Expression::AVX::broadcast (srcRangeStartNegated);
        srcDstLenRatioSIMD.avx = Expression::AVX::broadcast (srcDstLenRatio);
        dstRangeStartSIMD.avx = Expression::AVX::broadcast (dstRangeStart);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires archX64 && has::getAVX<SrcType>
    {
        using Reg = typename Expression::AVX;

        return Reg::fma (Reg::add (src.getAVX (i), srcRangeStartNegatedSIMD.avx), srcDstLenRatioSIMD.avx, dstRangeStartSIMD.avx);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const
    requires has::prepareSSEEvaluation<SrcType>
    {
        src.prepareSSEEvaluation();
        srcRangeStartNegatedSIMD.sse = Expression::SSE::broadcast (srcRangeStartNegated);
        srcDstLenRatioSIMD.sse = Expression::SSE::broadcast (srcDstLenRatio);
        dstRangeStartSIMD.sse = Expression::SSE::broadcast (dstRangeStart);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires archX64 && has::getSSE<SrcType>
    {
        using Reg = typename Expression::SSE;

        return Reg::add (Reg::mul (Reg::add (src.getSSE (i), srcRangeStartNegatedSIMD.sse), srcDstLenRatioSIMD.sse), dstRangeStartSIMD.sse);
    }

    VCTR_FORCEDINLINE void prepareNeonEvaluation() const
    requires has::prepareNeonEvaluation<SrcType>
    {
        src.prepareNeonEvaluation();
        srcRangeStartNegatedSIMD.neon = Expression::Neon::broadcast (srcRangeStartNegated);
        srcDstLenRatioSIMD.neon = Expression::Neon::broadcast (srcDstLenRatio);
        dstRangeStartSIMD.neon = Expression::Neon::broadcast (dstRangeStart);
    }

    VCTR_FORCEDINLINE NeonRegister<value_type> getNeon (size_t i) const
    requires archARM && has::getNeon<SrcType>
    {
        using Reg = typename Expression::Neon;

        return Reg::fma (Reg::add (src.getNeon (i), srcRangeStartNegatedSIMD.neon), srcDstLenRatioSIMD.neon, dstRangeStartSIMD.neon);
    }

private:
    //==============================================================================
    value_type srcRangeStartNegated = 0;
    value_type srcDstLenRatio = 0;
    value_type dstRangeStart = 0;
    mutable SIMDRegisterUnion<Expression> srcRangeStartNegatedSIMD {};
    mutable SIMDRegisterUnion<Expression> srcDstLenRatioSIMD {};
    mutable SIMDRegisterUnion<Expression> dstRangeStartSIMD {};
};

template <size_t extent, class SrcType, is::rangeWithValueType<ValueType<SrcType>> RangeType>
requires is::realFloatNumber<ValueType<SrcType>>
class MapFrom0To1 : ExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcType>;

    VCTR_COMMON_UNARY_EXPRESSION_MEMBERS (MapFrom0To1, src)

    constexpr void applyRuntimeArgs (RangeType newDstRange)
    {
        detail::assertFiniteMapRange (newDstRange);

        dstRangeStart = newDstRange.getStart();
        dstRangeLen = newDstRange.getLength();
    }

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
        return src[i] * dstRangeLen + dstRangeStart;
    }

    //==============================================================================
    // Platform Vector Operation Implementation
    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForAccelerateRealFloatVectorOp<SrcType, value_type, detail::dontPreferIfIppAndAccelerateAreAvailable>
    {
        const auto s = size();

        Expression::Accelerate::mul (src.evalNextVectorOpInExpressionChain (dst), dstRangeLen, dst, s);
        Expression::Accelerate::add (dst, dstRangeStart, dst, s);

        return dst;
    }

    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForIppRealFloatVectorOp<SrcType, value_type, detail::preferIfIppAndAccelerateAreAvailable>
    {
        const auto s = sizeToInt (size());

        Expression::IPP::mul (src.evalNextVectorOpInExpressionChain (dst), dstRangeLen, dst, s);
        Expression::IPP::add (dst, dstRangeStart, dst, s);

        return dst;
    }

    //==============================================================================
    // SIMD Implementation
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") void prepareAVXEvaluation() const
    requires has::prepareAVXEvaluation<SrcType>
    {
        src.prepareAVXEvaluation();
        dstRangeLenSIMD.avx = Expression::AVX::broadcast (dstRangeLen);
        dstRangeStartSIMD.avx = Expression::AVX::broadcast (dstRangeStart);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires archX64 && has::getAVX<SrcType>
    {
        using Reg = typename Expression::AVX;

        return Reg::fma (src.getAVX (i), dstRangeLenSIMD.avx, dstRangeStartSIMD.avx);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const
    requires has::prepareSSEEvaluation<SrcType>
    {
        src.prepareSSEEvaluation();
        dstRangeLenSIMD.sse = Expression::SSE::broadcast (dstRangeLen);
        dstRangeStartSIMD.sse = Expression::SSE::broadcast (dstRangeStart);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires archX64 && has::getSSE<SrcType>
    {
        using Reg = typename Expression::SSE;

        return Reg::add (Reg::mul (src.getSSE (i), dstRangeLenSIMD.sse), dstRangeStartSIMD.sse);
    }

    VCTR_FORCEDINLINE void prepareNeonEvaluation() const
    requires has::prepareNeonEvaluation<SrcType>
    {
        src.prepareNeonEvaluation();
        dstRangeLenSIMD.neon = Expression::Neon::broadcast (dstRangeLen);
        dstRangeStartSIMD.neon = Expression::Neon::broadcast (dstRangeStart);
    }

    VCTR_FORCEDINLINE NeonRegister<value_type> getNeon (size_t i) const
    requires archARM && has::getNeon<SrcType>
    {
        using Reg = typename Expression::Neon;

        return Reg::fma (src.getNeon (i), dstRangeLenSIMD.neon, dstRangeStartSIMD.neon);
    }

private:
    //==============================================================================
    value_type dstRangeStart = 0;
    value_type dstRangeLen = 0;
    mutable SIMDRegisterUnion<Expression> dstRangeLenSIMD {};
    mutable SIMDRegisterUnion<Expression> dstRangeStartSIMD {};
};

template <size_t extent, class SrcType, is::rangeWithValueType<ValueType<SrcType>> RangeType>
requires is::realFloatNumber<ValueType<SrcType>>
class MapTo0To1 : ExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcType>;

    VCTR_COMMON_UNARY_EXPRESSION_MEMBERS (MapTo0To1, src)

    constexpr void applyRuntimeArgs (RangeType newSrcRange)
    {
        detail::assertFiniteMapRange (newSrcRange);
        VCTR_ASSERT (newSrcRange.getLength() != value_type (0));

        srcRangeStartNegated = -newSrcRange.getStart();
        srcRangeLen = newSrcRange.getLength();
    }

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
        return (src[i] + srcRangeStartNegated) / srcRangeLen;
    }

    //==============================================================================
    // Platform Vector Operation Implementation
    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForAccelerateRealFloatVectorOp<SrcType, value_type, detail::dontPreferIfIppAndAccelerateAreAvailable>
    {
        const auto s = size();

        Expression::Accelerate::add (src.evalNextVectorOpInExpressionChain (dst), srcRangeStartNegated, dst, s);
        Expression::Accelerate::div (dst, srcRangeLen, dst, s);

        return dst;
    }

    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForIppRealFloatVectorOp<SrcType, value_type, detail::preferIfIppAndAccelerateAreAvailable>
    {
        const auto s = sizeToInt (size());

        Expression::IPP::add (src.evalNextVectorOpInExpressionChain (dst), srcRangeStartNegated, dst, s);
        Expression::IPP::div (dst, srcRangeLen, dst, s);

        return dst;
    }

    //==============================================================================
    // SIMD Implementation
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") void prepareAVXEvaluation() const
    requires has::prepareAVXEvaluation<SrcType>
    {
        src.prepareAVXEvaluation();
        srcRangeStartNegatedSIMD.avx = Expression::AVX::broadcast (srcRangeStartNegated);
        srcRangeLenSIMD.avx = Expression::AVX::broadcast (srcRangeLen);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires archX64 && has::getAVX<SrcType>
    {
        using Reg = typename Expression::AVX;

        return Reg::div (Reg::add (src.getAVX (i), srcRangeStartNegatedSIMD.avx), srcRangeLenSIMD.avx);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const
    requires has::prepareSSEEvaluation<SrcType>
    {
        src.prepareSSEEvaluation();
        srcRangeStartNegatedSIMD.sse = Expression::SSE::broadcast (srcRangeStartNegated);
        srcRangeLenSIMD.sse = Expression::SSE::broadcast (srcRangeLen);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires archX64 && has::getSSE<SrcType>
    {
        using Reg = typename Expression::SSE;

        return Reg::div (Reg::add (src.getSSE (i), srcRangeStartNegatedSIMD.sse), srcRangeLenSIMD.sse);
    }

    VCTR_FORCEDINLINE void prepareNeonEvaluation() const
    requires has::prepareNeonEvaluation<SrcType>
    {
        src.prepareNeonEvaluation();
        srcRangeStartNegatedSIMD.neon = Expression::Neon::broadcast (srcRangeStartNegated);
        srcRangeLenSIMD.neon = Expression::Neon::broadcast (srcRangeLen);
    }

    VCTR_FORCEDINLINE NeonRegister<value_type> getNeon (size_t i) const
    requires archARM && has::getNeon<SrcType>
    {
        using Reg = typename Expression::Neon;

        return Reg::div (Reg::add (src.getNeon (i), srcRangeStartNegatedSIMD.neon), srcRangeLenSIMD.neon);
    }

private:
    //==============================================================================
    value_type srcRangeStartNegated = 0;
    value_type srcRangeLen = 0;
    mutable SIMDRegisterUnion<Expression> srcRangeStartNegatedSIMD {};
    mutable SIMDRegisterUnion<Expression> srcRangeLenSIMD {};
};

} // namespace vctr::expressions

namespace vctr
{

/** Maps all source element values from srcValueRange to values in dstValueRange.

    The expression does not check if the source values are actually in the expected range.
    All range bounds must be finite and the source range must not be empty, which is asserted in debug builds.
    Due to floating point rounding, results for source values at or close to the end of the source range can exceed
    the destination range by a few ULP. Clamp the result if you need a hard guarantee.

    @ingroup Expressions
 */
template <is::range RangeType>
auto map (RangeType&& srcValueRange, RangeType&& dstValueRange)
{
    return makeTemplateExpressionChainBuilderWithRuntimeArgs<expressions::Map, std::remove_cvref_t<RangeType>> (std::forward<RangeType> (srcValueRange), std::forward<RangeType> (dstValueRange));
}

/** Maps all source element values from the range srcValueRangeStart to srcValueRangeEnd to values in [dstValueRangeStart, dstValueRangeEnd].

    The expression does not check if the source values are actually in the expected range.
    All range bounds must be finite and the source range must not be empty, which is asserted in debug builds.
    Due to floating point rounding, results for source values at or close to the end of the source range can exceed
    the destination range by a few ULP. Clamp the result if you need a hard guarantee.

    @ingroup Expressions
 */
template <is::realFloatNumber T>
auto map (T srcValueRangeStart, T srcValueRangeEnd, T dstValueRangeStart, T dstValueRangeEnd)
{
    return map (Range (srcValueRangeStart, srcValueRangeEnd), Range (dstValueRangeStart, dstValueRangeEnd));
}

/** Maps all source element values from the range [0.0 to 1.0] to values in dstValueRange.

    The expression does not check if the source values are actually in the expected range.
    All range bounds must be finite, which is asserted in debug builds.
    Due to floating point rounding, results for source values at or close to the end of the source range can exceed
    the destination range by a few ULP. Clamp the result if you need a hard guarantee.

    @ingroup Expressions
 */
template <is::range RangeType>
auto mapFrom0To1 (RangeType&& dstValueRange)
{
    return makeTemplateExpressionChainBuilderWithRuntimeArgs<expressions::MapFrom0To1, std::remove_cvref_t<RangeType>> (std::forward<RangeType> (dstValueRange));
}

/** Maps all source element values from the range [0.0 to 1.0] to values in the range from [dstValueRangeStart to dstValueRangeEnd].

    The expression does not check if the source values are actually in the expected range.
    All range bounds must be finite, which is asserted in debug builds.
    Due to floating point rounding, results for source values at or close to the end of the source range can exceed
    the destination range by a few ULP. Clamp the result if you need a hard guarantee.

    @ingroup Expressions
 */
template <is::realFloatNumber T>
auto mapFrom0To1 (T dstValueRangeStart, T dstValueRangeEnd)
{
    return mapFrom0To1 (vctr::Range (dstValueRangeStart, dstValueRangeEnd));
}

/** Maps all source element values from srcValueRange to values in the range [0.0 to 1.0].

    The expression does not check if the source values are actually in the expected range.
    The range bounds must be finite and the range must not be empty, which is asserted in debug builds.

    @ingroup Expressions
 */
template <is::range RangeType>
auto mapTo0To1 (RangeType&& srcValueRange)
{
    return makeTemplateExpressionChainBuilderWithRuntimeArgs<expressions::MapTo0To1, std::remove_cvref_t<RangeType>> (std::forward<RangeType> (srcValueRange));
}

/** Maps all source element values from the range [srcValueRangeStart to srcValueRangeEnd] to values in the range [0.0 to 1.0].

    The expression does not check if the source values are actually in the expected range.
    The range bounds must be finite and the range must not be empty, which is asserted in debug builds.

    @ingroup Expressions
 */
template <is::realFloatNumber T>
auto mapTo0To1 (T srcValueRangeStart, T srcValueRangeEnd)
{
    return mapTo0To1 (Range (srcValueRangeStart, srcValueRangeEnd));
}

}