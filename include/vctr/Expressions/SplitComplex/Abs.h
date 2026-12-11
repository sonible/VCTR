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
/** The magnitude of each value in a split-complex source, created by vctr::abs.

    This is a real valued expression, which can be assigned to a real valued VCTR container or chained with other real
    valued expressions.
 */
template <size_t extent, is::splitComplexExpression SrcType>
class Abs<extent, SrcType> : public ExpressionTemplateBase
{
public:
    using value_type = ValueType<SrcType>;

    VCTR_COMMON_UNARY_FROM_SPLIT_COMPLEX_EXPRESSION_MEMBERS (Abs, src)

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
        const auto normSquared = SplitComplexOps::normSquared (src[i]);

#if VCTR_USE_GCEM
        if (std::is_constant_evaluated())
            return gcem::sqrt (normSquared);
#endif

        return std::sqrt (normSquared);
    }

    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_UNARY_EXPRESSION_MEMBER_FUNCTIONS

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && has::getAVX<SrcType>)
    {
        return AVXRegister<value_type>::sqrt (SplitComplexOps::normSquared (src.getAVX (i)));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && has::getSSE<SrcType>)
    {
        return SSERegister<value_type>::sqrt (SplitComplexOps::normSquared (src.getSSE (i)));
    }

    NeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && has::getNeon<SrcType>)
    {
        return NeonRegister<value_type>::sqrt (SplitComplexOps::normSquared (src.getNeon (i)));
    }
};
} // namespace vctr::expressions
