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
/** Computes acc + a * b for split-complex sources, using fused multiply-add instructions where available. */
template <size_t extent, class SrcAccType, class SrcAType, class SrcBType>
class SplitComplexMultiplyAccumulate : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcAType>;

private:
    using Expression = ExpressionTypes<value_type, SrcAccType, SrcAType, SrcBType>;

    SrcAccType acc;
    SrcAType srcA;
    SrcBType srcB;

public:
    template <class Acc, class SrcA, class SrcB>
    constexpr SplitComplexMultiplyAccumulate (Acc&& accumulator, SrcA&& a, SrcB&& b)
        : acc (std::forward<Acc> (accumulator)),
          srcA (std::forward<SrcA> (a)),
          srcB (std::forward<SrcB> (b))
    {}

    constexpr size_t size() const { return srcA.size(); }

    constexpr bool isNotAliased (const void* re, const void* im) const
    {
        return acc.isNotAliased (re, im) && srcA.isNotAliased (re, im) && srcB.isNotAliased (re, im);
    }

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const
    {
        return SplitComplexOps::mulAdd (acc[i], srcA[i], srcB[i]);
    }

    //==============================================================================
    void prepareNeonEvaluation() const
    requires has::prepareNeonEvaluation<SrcAccType> && has::prepareNeonEvaluation<SrcAType> && has::prepareNeonEvaluation<SrcBType>
    {
        acc.prepareNeonEvaluation();
        srcA.prepareNeonEvaluation();
        srcB.prepareNeonEvaluation();
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("avx") void prepareAVXEvaluation() const
    requires has::prepareAVXEvaluation<SrcAccType> && has::prepareAVXEvaluation<SrcAType> && has::prepareAVXEvaluation<SrcBType>
    {
        acc.prepareAVXEvaluation();
        srcA.prepareAVXEvaluation();
        srcB.prepareAVXEvaluation();
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const
    requires has::prepareSSEEvaluation<SrcAccType> && has::prepareSSEEvaluation<SrcAType> && has::prepareSSEEvaluation<SrcBType>
    {
        acc.prepareSSEEvaluation();
        srcA.prepareSSEEvaluation();
        srcB.prepareSSEEvaluation();
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcAccType> && has::getAVX<SrcAType> && has::getAVX<SrcBType>)
    {
        return SplitComplexOps::mulAdd (acc.getAVX (i), srcA.getAVX (i), srcB.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcAccType> && has::getSSE<SrcAType> && has::getSSE<SrcBType>)
    {
        return SplitComplexOps::mulAdd (acc.getSSE (i), srcA.getSSE (i), srcB.getSSE (i));
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcAccType> && has::getNeon<SrcAType> && has::getNeon<SrcBType>)
    {
        return SplitComplexOps::mulAdd (acc.getNeon (i), srcA.getNeon (i), srcB.getNeon (i));
    }
};

//==============================================================================
/** Computes acc - a * b for split-complex sources, using fused multiply-add instructions where available. */
template <size_t extent, class SrcAccType, class SrcAType, class SrcBType>
class SplitComplexMultiplySubtract : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcAType>;

private:
    using Expression = ExpressionTypes<value_type, SrcAccType, SrcAType, SrcBType>;

    SrcAccType acc;
    SrcAType srcA;
    SrcBType srcB;

public:
    template <class Acc, class SrcA, class SrcB>
    constexpr SplitComplexMultiplySubtract (Acc&& accumulator, SrcA&& a, SrcB&& b)
        : acc (std::forward<Acc> (accumulator)),
          srcA (std::forward<SrcA> (a)),
          srcB (std::forward<SrcB> (b))
    {}

    constexpr size_t size() const { return srcA.size(); }

    constexpr bool isNotAliased (const void* re, const void* im) const
    {
        return acc.isNotAliased (re, im) && srcA.isNotAliased (re, im) && srcB.isNotAliased (re, im);
    }

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const
    {
        return SplitComplexOps::mulSub (acc[i], srcA[i], srcB[i]);
    }

    //==============================================================================
    void prepareNeonEvaluation() const
    requires has::prepareNeonEvaluation<SrcAccType> && has::prepareNeonEvaluation<SrcAType> && has::prepareNeonEvaluation<SrcBType>
    {
        acc.prepareNeonEvaluation();
        srcA.prepareNeonEvaluation();
        srcB.prepareNeonEvaluation();
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("avx") void prepareAVXEvaluation() const
    requires has::prepareAVXEvaluation<SrcAccType> && has::prepareAVXEvaluation<SrcAType> && has::prepareAVXEvaluation<SrcBType>
    {
        acc.prepareAVXEvaluation();
        srcA.prepareAVXEvaluation();
        srcB.prepareAVXEvaluation();
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const
    requires has::prepareSSEEvaluation<SrcAccType> && has::prepareSSEEvaluation<SrcAType> && has::prepareSSEEvaluation<SrcBType>
    {
        acc.prepareSSEEvaluation();
        srcA.prepareSSEEvaluation();
        srcB.prepareSSEEvaluation();
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcAccType> && has::getAVX<SrcAType> && has::getAVX<SrcBType>)
    {
        return SplitComplexOps::mulSub (acc.getAVX (i), srcA.getAVX (i), srcB.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcAccType> && has::getSSE<SrcAType> && has::getSSE<SrcBType>)
    {
        return SplitComplexOps::mulSub (acc.getSSE (i), srcA.getSSE (i), srcB.getSSE (i));
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcAccType> && has::getNeon<SrcAType> && has::getNeon<SrcBType>)
    {
        return SplitComplexOps::mulSub (acc.getNeon (i), srcA.getNeon (i), srcB.getNeon (i));
    }
};
} // namespace vctr::expressions

namespace vctr
{
/** Computes the multiply-accumulate operation (a * b) + c for split-complex sources.

    This evaluates each element with four fused multiply-add instructions where available, which is faster than
    a * b + c. Assigning `x += a * b` to a split-complex container uses this expression automatically.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcAType, is::anySplitComplexVectorOrExpression SrcBType, is::anySplitComplexVectorOrExpression SrcCType>
requires std::same_as<ValueType<SrcAType>, ValueType<SrcBType>> && std::same_as<ValueType<SrcAType>, ValueType<SrcCType>>
constexpr auto multiplyAccumulate (SrcAType&& a, SrcBType&& b, SrcCType&& c)
{
    assertCommonSize (a, b, c);
    return ::vctr::detail::makeSplitComplexExpressionFromOperands<expressions::SplitComplexMultiplyAccumulate> (std::forward<SrcCType> (c), std::forward<SrcAType> (a), std::forward<SrcBType> (b));
}

/** Computes the multiply-subtract operation c - (a * b) for split-complex sources.

    This evaluates each element with four fused multiply-add instructions where available, which is faster than
    c - a * b. Assigning `x -= a * b` to a split-complex container uses this expression automatically.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcAType, is::anySplitComplexVectorOrExpression SrcBType, is::anySplitComplexVectorOrExpression SrcCType>
requires std::same_as<ValueType<SrcAType>, ValueType<SrcBType>> && std::same_as<ValueType<SrcAType>, ValueType<SrcCType>>
constexpr auto multiplySubtract (SrcAType&& a, SrcBType&& b, SrcCType&& c)
{
    assertCommonSize (a, b, c);
    return ::vctr::detail::makeSplitComplexExpressionFromOperands<expressions::SplitComplexMultiplySubtract> (std::forward<SrcCType> (c), std::forward<SrcAType> (a), std::forward<SrcBType> (b));
}
} // namespace vctr
