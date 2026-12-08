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
/** Converts the values of a split-complex source into interleaved std::complex values. */
template <size_t extent, class SrcType>
class SplitComplexToInterleaved : public ExpressionTemplateBase
{
public:
    using value_type = std::complex<ValueType<SrcType>>;

    VCTR_COMMON_UNARY_FROM_SPLIT_COMPLEX_EXPRESSION_MEMBERS (SplitComplexToInterleaved, src)

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const { return src[i]; }
};
} // namespace vctr::expressions

namespace vctr
{
/** Returns an expression that converts a split-complex source into interleaved std::complex values.

    This is the counterpart of constructing a split-complex container from an interleaved container. Assigning a
    split-complex expression evaluates it directly into the interleaved destination, without a split-complex
    intermediate buffer, e.g.

    @code
    vctr::Vector<std::complex<float>> product = vctr::realImagToComplex (a * b);
    @endcode

    If the source is a split-complex container, its real and imaginary parts are passed on to
    realImagToComplex (RealType&&, ImagType&&) as spans, so Apple Accelerate or Intel IPP is used if available.

    @ingroup Expressions
 */
template <is::anySplitComplexVectorOrExpression SrcType>
constexpr auto realImagToComplex (SrcType&& src)
{
    if constexpr (is::derivedFromSplitComplexBase<SrcType>)
    {
        return realImagToComplex (src.real(), src.imag());
    }
    else
    {
        using Src = std::remove_cvref_t<SrcType>;
        return expressions::SplitComplexToInterleaved<extentOf<Src>, Src> (std::forward<SrcType> (src));
    }
}
} // namespace vctr
