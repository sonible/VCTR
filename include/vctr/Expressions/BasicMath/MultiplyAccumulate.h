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

//==============================================================================
/** Multiply-Accumulates three vector like types. */
template <size_t extent, class SrcAType, class SrcBType, class SrcCType>
requires are::same<ValueType<SrcAType>, ValueType<SrcBType>, ValueType<SrcCType>>
class MultiplyAccumulateVectors : ExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcAType>;

private:
    using Expression = ExpressionTypes<value_type, SrcAType, SrcBType, SrcCType>;

    using SrcAStorageInfoType = std::invoke_result_t<decltype (&std::remove_cvref_t<SrcAType>::getStorageInfo), SrcAType>;
    using SrcBStorageInfoType = std::invoke_result_t<decltype (&std::remove_cvref_t<SrcBType>::getStorageInfo), SrcBType>;
    using SrcCStorageInfoType = std::invoke_result_t<decltype (&std::remove_cvref_t<SrcCType>::getStorageInfo), SrcCType>;

    SrcAType srcA;
    SrcBType srcB;
    SrcCType srcC;

    const CombinedStorageInfo<std::remove_cvref_t<SrcAStorageInfoType>, std::remove_cvref_t<SrcBStorageInfoType>, std::remove_cvref_t<SrcCStorageInfoType>> storageInfo;

    static constexpr bool allSourcesAreContainers = is::anyVctr<SrcAType> && is::anyVctr<SrcBType> && is::anyVctr<SrcCType>;

public:
    template <class SrcA, class SrcB, class SrcC>
    constexpr MultiplyAccumulateVectors (SrcA&& a, SrcB&& b, SrcC&& c)
        : srcA (std::forward<SrcA> (a)),
          srcB (std::forward<SrcB> (b)),
          srcC (std::forward<SrcC> (c)),
          storageInfo (srcA.getStorageInfo(), srcB.getStorageInfo(), srcC.getStorageInfo())
    {}

    constexpr const auto& getStorageInfo() const { return storageInfo; }

    constexpr size_t size() const { return srcA.size(); }

    constexpr bool isNotAliased (const void*) const
    {
        // The platform vector op is only implemented for container sources. It reads them directly and works in place,
        // so it is safe even if the destination is one of the sources.
        return allSourcesAreContainers;
    }

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
        return value_type (srcA[i] * srcB[i] + srcC[i]);
    }

    //==============================================================================
    // Platform Vector Operation Implementation
    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires platformApple && allSourcesAreContainers && Expression::allElementTypesSame && is::realOrComplexFloatNumber<value_type>
    {
        Expression::Accelerate::multiplyAdd (srcA.data(), srcB.data(), srcC.data(), dst, size());
        return dst;
    }

    //==============================================================================
    void prepareNeonEvaluation() const
    requires ::vctr::has::prepareNeonEvaluation<SrcAType> && ::vctr::has::prepareNeonEvaluation<SrcBType> && ::vctr::has::prepareNeonEvaluation<SrcCType>
    {
        srcA.prepareNeonEvaluation();
        srcB.prepareNeonEvaluation();
        srcC.prepareNeonEvaluation();
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("avx") void prepareAVXEvaluation() const
    requires (::vctr::has::prepareAVXEvaluation<SrcAType> && ::vctr::has::prepareAVXEvaluation<SrcBType> && ::vctr::has::prepareAVXEvaluation<SrcCType> && Expression::CommonElement::isRealFloat)
    {
        srcA.prepareAVXEvaluation();
        srcB.prepareAVXEvaluation();
        srcC.prepareAVXEvaluation();
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("avx2") void prepareAVXEvaluation() const
    requires (::vctr::has::prepareAVXEvaluation<SrcAType> && ::vctr::has::prepareAVXEvaluation<SrcBType> && ::vctr::has::prepareAVXEvaluation<SrcCType> && Expression::CommonElement::isInt)
    {
        srcA.prepareAVXEvaluation();
        srcB.prepareAVXEvaluation();
        srcC.prepareAVXEvaluation();
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const
    requires ::vctr::has::prepareSSEEvaluation<SrcAType> && ::vctr::has::prepareSSEEvaluation<SrcBType> && ::vctr::has::prepareSSEEvaluation<SrcCType>
    {
        srcA.prepareSSEEvaluation();
        srcB.prepareSSEEvaluation();
        srcC.prepareSSEEvaluation();
    }

    // AVX Implementation
    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcAType> && has::getAVX<SrcBType> && has::getAVX<SrcCType> && Expression::allElementTypesSame && Expression::CommonElement::isRealFloat)
    {
        return Expression::AVX::fma (srcA.getAVX (i), srcB.getAVX (i), srcC.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("avx2") AVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcAType> && has::getAVX<SrcBType> && has::getAVX<SrcCType> && Expression::allElementTypesSame && (Expression::CommonElement::isInt32 || Expression::CommonElement::isUint32))
    {
        return Expression::AVX::add (Expression::AVX::mul (srcA.getAVX (i), srcB.getAVX (i)), srcC.getAVX (i));
    }

    // SSE Implementation
    // There is no fused multiply-add on SSE, so results may differ slightly from the AVX and Neon versions
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcAType> && has::getSSE<SrcBType> && has::getSSE<SrcCType> && Expression::allElementTypesSame && (Expression::CommonElement::isRealFloat || (Expression::CommonElement::isInt32 || Expression::CommonElement::isUint32)))
    {
        return Expression::SSE::add (Expression::SSE::mul (srcA.getSSE (i), srcB.getSSE (i)), srcC.getSSE (i));
    }

    //==============================================================================
    // NEON Implementation
    NeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcAType> && has::getNeon<SrcBType> && has::getNeon<SrcCType> && Expression::allElementTypesSame && Expression::CommonElement::isRealFloat)
    {
        return Expression::Neon::fma (srcA.getNeon (i), srcB.getNeon (i), srcC.getNeon (i));
    }

    NeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcAType> && has::getNeon<SrcBType> && has::getNeon<SrcCType> && Expression::allElementTypesSame && (Expression::CommonElement::isInt32 || Expression::CommonElement::isUint32))
    {
        return Expression::Neon::add (Expression::Neon::mul (srcA.getNeon (i), srcB.getNeon (i)), srcC.getNeon (i));
    }
};

} // namespace vctr::expressions

namespace vctr
{

/** Computes the multiply-accumulate operation (a * b) + c.

    This is usually faster than evaluating these operations individually as it exploits
    special hardware instructions. Prefer this for performance critical DSP implementations.

    @ingroup Expressions
 */
template <class SrcAType, class SrcBType, class SrcCType>
requires (is::anyVctrOrExpression<std::remove_cvref_t<SrcAType>> &&
          is::anyVctrOrExpression<std::remove_cvref_t<SrcBType>> &&
          is::anyVctrOrExpression<std::remove_cvref_t<SrcCType>>)
constexpr auto multiplyAccumulate (SrcAType&& a, SrcBType&& b, SrcCType&& c)
{
    assertCommonSize (a, b, c);
    constexpr auto extent = getCommonExtent<SrcAType, SrcBType, SrcCType>();

    return expressions::MultiplyAccumulateVectors<extent, SrcAType, SrcBType, SrcCType> (std::forward<SrcAType> (a), std::forward<SrcBType> (b), std::forward<SrcCType> (c));
}
} // namespace vctr
