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
/** Combines a real valued source holding the real parts and one holding the imaginary parts into split-complex values.

    The sources are real valued containers or expressions. They are held like the sources of real valued expressions,
    which means that container sources passed as lvalues are held by reference.
 */
template <size_t extent, class SrcAType, class SrcBType>
class SplitComplexFromRealImag : SplitComplexExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcAType>;

private:
    using Expression = ExpressionTypes<value_type, SrcAType, SrcBType>;

    SrcAType srcA;
    SrcBType srcB;

public:
    template <class SrcA, class SrcB>
    constexpr SplitComplexFromRealImag (SrcA&& realParts, SrcB&& imagParts)
        : srcA (std::forward<SrcA> (realParts)),
          srcB (std::forward<SrcB> (imagParts))
    {}

    constexpr size_t size() const { return srcA.size(); }

    constexpr bool isNotAliased (const void* re, const void* im) const
    {
        return srcA.isNotAliased (re) && srcA.isNotAliased (im) && srcB.isNotAliased (re) && srcB.isNotAliased (im);
    }

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return { srcA[i], srcB[i] }; }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_BINARY_EXPRESSION_MEMBER_FUNCTIONS (srcA, srcB)

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcAType> && has::getAVX<SrcBType>)
    {
        return { srcA.getAVX (i), srcB.getAVX (i) };
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcAType> && has::getSSE<SrcBType>)
    {
        return { srcA.getSSE (i), srcB.getSSE (i) };
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcAType> && has::getNeon<SrcBType>)
    {
        return { srcA.getNeon (i), srcB.getNeon (i) };
    }
};
} // namespace vctr::expressions

namespace vctr
{
/** Combines a real valued expression or container holding the real parts and one holding the imaginary parts into a
    split-complex expression.

    The two sources must have the same size. This allows to use the result of real valued expressions as split-complex
    operands, e.g.

    @code
    splitComplexVector = vctr::makeSplitComplexExpression (vctr::cos << phase, vctr::sin << phase) * otherSplitComplexVector;
    @endcode

    @ingroup Expressions
 */
template <is::anyVctrOrExpression RealType, is::anyVctrOrExpression ImagType>
requires is::realFloatNumber<ValueType<RealType>> && std::same_as<ValueType<RealType>, ValueType<ImagType>>
constexpr auto makeSplitComplexExpression (RealType&& realParts, ImagType&& imagParts)
{
    assertCommonSize (realParts, imagParts);
    constexpr auto extent = getCommonExtent<RealType, ImagType>();
    return expressions::SplitComplexFromRealImag<extent, RealType, ImagType> (std::forward<RealType> (realParts), std::forward<ImagType> (imagParts));
}
} // namespace vctr
