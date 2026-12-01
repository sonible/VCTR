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

template <size_t extent, class SrcAType, class SrcBType>
class PowVectors : ExpressionTemplateBase
{
public:
    using CommonType = std::common_type_t<ValueType<SrcAType>, ValueType<SrcBType>>;
    using value_type = std::conditional_t<std::integral<CommonType>, double, CommonType>;

    VCTR_COMMON_BINARY_VEC_VEC_EXPRESSION_MEMBERS (PowVectors, srcBase, srcExp)

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
#if VCTR_USE_GCEM
        if constexpr (! is::complexFloatNumber<value_type>)
        {
            if (std::is_constant_evaluated())
                return value_type (gcem::pow (srcBase[i], srcExp[i]));
        }
#endif

        return value_type (std::pow (srcBase[i], srcExp[i]));
    }

    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForAccelerateRealFloatBinaryVectorOp<SrcAType, SrcBType, CommonType, detail::dontPreferIfIppAndAccelerateAreAvailable>
    {
        Expression::Accelerate::pow (srcBase.evalNextVectorOpInExpressionChain (dst), srcExp.evalNextVectorOpInExpressionChain (dst), dst, sizeToInt (size()));
        return dst;
    }

    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForIppRealOrComplexComplexFloatBinaryVectorOp<SrcAType, SrcBType, CommonType, detail::preferIfIppAndAccelerateAreAvailable>
    {
        Expression::IPP::pow (srcBase.evalNextVectorOpInExpressionChain (dst), srcExp.evalNextVectorOpInExpressionChain (dst), dst, sizeToInt (size()));
        return dst;
    }

    //==============================================================================
    VCTR_FORWARD_PREPARE_SIMD_EVALUATION_BINARY_EXPRESSION_MEMBER_FUNCTIONS (srcBase, srcExp)

    // SIMD Implementation, based on vendor vector math libraries (Apple vForce, MSVC SVML)
    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires archX64 && hasSVML && has::getAVX<SrcAType> && has::getAVX<SrcBType> && Expression::allElementTypesSame && is::realFloatNumber<value_type>
    {
        return Expression::AVX::pow (srcBase.getAVX (i), srcExp.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires is::suitableForVfpOrSvmlSSERegisterFunction<value_type> && has::getSSE<SrcAType> && has::getSSE<SrcBType> && Expression::allElementTypesSame
    {
        return Expression::SSE::pow (srcBase.getSSE (i), srcExp.getSSE (i));
    }

    NeonRegister<value_type> getNeon (size_t i) const
    requires is::suitableForAccelerateNeonOp<value_type, SrcAType, SrcBType> && Expression::allElementTypesSame
    {
        return Expression::Neon::pow (srcBase.getNeon (i), srcExp.getNeon (i));
    }
};

template <size_t extent, class SrcType>
class PowSingleExponent : ExpressionTemplateBase
{
public:
    using value_type = std::conditional_t<std::is_integral_v<ValueType<SrcType>>, double, ValueType<SrcType>>;

    VCTR_COMMON_BINARY_SINGLE_VEC_EXPRESSION_MEMBERS (PowSingleExponent, base, exp)

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
#if VCTR_USE_GCEM
        if constexpr (! is::complexFloatNumber<value_type>)
        {
            if (std::is_constant_evaluated())
                return value_type (gcem::pow (base[i], exp));
        }
#endif

        return value_type (std::pow (base[i], exp));
    }

    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForIppRealOrComplexFloatVectorOp<SrcType, ValueType<SrcType>>
    {
        Expression::IPP::pow (base.evalNextVectorOpInExpressionChain (dst), exp, dst, sizeToInt (size()));
        return dst;
    }

    //==============================================================================
    // SIMD Implementation, based on vendor vector math libraries (Apple vForce, MSVC SVML)
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") void prepareAVXEvaluation() const
    requires has::prepareAVXEvaluation<SrcType>
    {
        base.prepareAVXEvaluation();
        expSIMD.avx = Expression::AVX::broadcast (exp);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires archX64 && hasSVML && has::getAVX<SrcType> && Expression::allElementTypesSame && is::realFloatNumber<value_type>
    {
        return Expression::AVX::pow (base.getAVX (i), expSIMD.avx);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const
    requires has::prepareSSEEvaluation<SrcType>
    {
        base.prepareSSEEvaluation();
        expSIMD.sse = Expression::SSE::broadcast (exp);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires is::suitableForVfpOrSvmlSSERegisterFunction<value_type> && has::getSSE<SrcType> && Expression::allElementTypesSame
    {
        return Expression::SSE::pow (base.getSSE (i), expSIMD.sse);
    }

    void prepareNeonEvaluation() const
    requires has::prepareNeonEvaluation<SrcType>
    {
        base.prepareNeonEvaluation();
        expSIMD.neon = Expression::Neon::broadcast (exp);
    }

    NeonRegister<value_type> getNeon (size_t i) const
    requires is::suitableForAccelerateNeonOp<value_type, SrcType> && Expression::allElementTypesSame
    {
        return Expression::Neon::pow (base.getNeon (i), expSIMD.neon);
    }

private:
    mutable SIMDRegisterUnion<Expression> expSIMD {};
};

template <size_t extent, class SrcType>
class PowSingleBase : ExpressionTemplateBase
{
public:
    using value_type = std::conditional_t<std::is_integral_v<ValueType<SrcType>>, double, ValueType<SrcType>>;

    VCTR_COMMON_BINARY_SINGLE_VEC_EXPRESSION_MEMBERS (PowSingleBase, exp, base)

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
#if VCTR_USE_GCEM
        if constexpr (! is::complexFloatNumber<value_type>)
        {
            if (std::is_constant_evaluated())
                return value_type (gcem::pow (base, exp[i]));
        }
#endif

        return value_type (std::pow (base, exp[i]));
    }

    //==============================================================================
    // Platform Vector Operation Implementation
    // The platform libraries have no pow function with a scalar base, so we compute base^x = exp (x * ln (base)).
    // This only works for positive bases, other bases are computed with a scalar loop. The result can differ from
    // std::pow by a few ulp, more for large x * ln (base).
    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForAccelerateRealFloatVectorOp<SrcType, value_type, detail::dontPreferIfIppAndAccelerateAreAvailable>
    {
        const auto s = size();
        const auto* x = exp.evalNextVectorOpInExpressionChain (dst);

        if (base <= value_type (0))
            return evalScalar (x, dst);

        Expression::Accelerate::mul (x, std::log (base), dst, s);
        Expression::Accelerate::exp (dst, dst, sizeToInt (s));
        return dst;
    }

    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForIppRealFloatVectorOp<SrcType, value_type, detail::preferIfIppAndAccelerateAreAvailable>
    {
        const auto s = sizeToInt (size());
        const auto* x = exp.evalNextVectorOpInExpressionChain (dst);

        if (base <= value_type (0))
            return evalScalar (x, dst);

        Expression::IPP::mul (x, std::log (base), dst, s);
        Expression::IPP::exp (dst, dst, s);
        return dst;
    }

    //==============================================================================
    // SIMD Implementation, based on vendor vector math libraries (Apple vForce, MSVC SVML)
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") void prepareAVXEvaluation() const
    requires has::prepareAVXEvaluation<SrcType>
    {
        exp.prepareAVXEvaluation();
        baseSIMD.avx = Expression::AVX::broadcast (base);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires archX64 && hasSVML && has::getAVX<SrcType> && Expression::allElementTypesSame && is::realFloatNumber<value_type>
    {
        return Expression::AVX::pow (baseSIMD.avx, exp.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const
    requires has::prepareSSEEvaluation<SrcType>
    {
        exp.prepareSSEEvaluation();
        baseSIMD.sse = Expression::SSE::broadcast (base);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires is::suitableForVfpOrSvmlSSERegisterFunction<value_type> && has::getSSE<SrcType> && Expression::allElementTypesSame
    {
        return Expression::SSE::pow (baseSIMD.sse, exp.getSSE (i));
    }

    void prepareNeonEvaluation() const
    requires has::prepareNeonEvaluation<SrcType>
    {
        exp.prepareNeonEvaluation();
        baseSIMD.neon = Expression::Neon::broadcast (base);
    }

    NeonRegister<value_type> getNeon (size_t i) const
    requires is::suitableForAccelerateNeonOp<value_type, SrcType> && Expression::allElementTypesSame
    {
        return Expression::Neon::pow (baseSIMD.neon, exp.getNeon (i));
    }

private:
    const value_type* evalScalar (const value_type* x, value_type* dst) const
    {
        for (size_t i = 0; i < size(); ++i)
            dst[i] = std::pow (base, x[i]);

        return dst;
    }

    mutable SIMDRegisterUnion<Expression> baseSIMD {};
};

template <size_t extent, class SrcType, is::constant ConstantType>
class PowConstantExponent : ExpressionTemplateBase
{
public:
    using value_type = std::conditional_t<std::is_integral_v<ValueType<SrcType>>, double, ValueType<SrcType>>;

    static constexpr value_type exp = ConstantType::value;

    VCTR_COMMON_UNARY_EXPRESSION_MEMBERS (PowConstantExponent, src)

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
#if VCTR_USE_GCEM
        if constexpr (! is::complexFloatNumber<value_type>)
        {
            if (std::is_constant_evaluated())
                return value_type (gcem::pow (src[i], exp));
        }
#endif

        return value_type (std::pow (src[i], exp));
    }
    
    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForIppRealOrComplexFloatVectorOp<SrcType, ValueType<SrcType>>
    {
        Expression::IPP::pow (src.evalNextVectorOpInExpressionChain (dst), exp, dst, sizeToInt (size()));
        return dst;
    }

    //==============================================================================
    // SIMD Implementation, based on vendor vector math libraries (Apple vForce, MSVC SVML)
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") void prepareAVXEvaluation() const
    requires has::prepareAVXEvaluation<SrcType>
    {
        src.prepareAVXEvaluation();
        expSIMD.avx = Expression::AVX::broadcast (exp);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires archX64 && hasSVML && has::getAVX<SrcType> && Expression::allElementTypesSame && is::realFloatNumber<value_type>
    {
        return Expression::AVX::pow (src.getAVX (i), expSIMD.avx);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const
    requires has::prepareSSEEvaluation<SrcType>
    {
        src.prepareSSEEvaluation();
        expSIMD.sse = Expression::SSE::broadcast (exp);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires is::suitableForVfpOrSvmlSSERegisterFunction<value_type> && has::getSSE<SrcType> && Expression::allElementTypesSame
    {
        return Expression::SSE::pow (src.getSSE (i), expSIMD.sse);
    }

    void prepareNeonEvaluation() const
    requires has::prepareNeonEvaluation<SrcType>
    {
        src.prepareNeonEvaluation();
        expSIMD.neon = Expression::Neon::broadcast (exp);
    }

    NeonRegister<value_type> getNeon (size_t i) const
    requires is::suitableForAccelerateNeonOp<value_type, SrcType> && Expression::allElementTypesSame
    {
        return Expression::Neon::pow (src.getNeon (i), expSIMD.neon);
    }

private:
    mutable SIMDRegisterUnion<Expression> expSIMD {};
};

template <size_t extent, class SrcType, is::constant ConstantType>
class PowConstantBase : ExpressionTemplateBase
{
public:
    using value_type = std::conditional_t<std::is_integral_v<ValueType<SrcType>>, double, ValueType<SrcType>>;

    static constexpr value_type base = ConstantType::value;

    // Used to constrain the platform vector ops. Clang 15 instantiates the requires clauses of the member functions
    // together with the class, so the expression has to be valid for complex value types as well.
    static constexpr bool hasPositiveRealBase = []
    {
        if constexpr (is::realNumber<value_type>)
            return base > value_type (0);
        else
            return false;
    }();

    VCTR_COMMON_UNARY_EXPRESSION_MEMBERS (PowConstantBase, src)

    VCTR_FORCEDINLINE constexpr value_type operator[] (size_t i) const
    {
#if VCTR_USE_GCEM
        if constexpr (! is::complexFloatNumber<value_type>)
        {
            if (std::is_constant_evaluated())
                return value_type (gcem::pow (base, src[i]));
        }
#endif

        return value_type (std::pow (base, src[i]));
    }

    //==============================================================================
    // Platform Vector Operation Implementation
    // The platform libraries have no pow function with a scalar base, so we compute base^x = exp (x * ln (base)).
    // This only works for positive bases. The result can differ from std::pow by a few ulp, more for large x * ln (base).
    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForAccelerateRealFloatVectorOp<SrcType, value_type, detail::dontPreferIfIppAndAccelerateAreAvailable> && hasPositiveRealBase
    {
        const auto s = size();
        Expression::Accelerate::mul (src.evalNextVectorOpInExpressionChain (dst), std::log (base), dst, s);
        Expression::Accelerate::exp (dst, dst, sizeToInt (s));
        return dst;
    }

    VCTR_FORCEDINLINE const value_type* evalNextVectorOpInExpressionChain (value_type* dst) const
    requires is::suitableForIppRealFloatVectorOp<SrcType, value_type, detail::preferIfIppAndAccelerateAreAvailable> && hasPositiveRealBase
    {
        const auto s = sizeToInt (size());
        Expression::IPP::mul (src.evalNextVectorOpInExpressionChain (dst), std::log (base), dst, s);
        Expression::IPP::exp (dst, dst, s);
        return dst;
    }

    //==============================================================================
    // SIMD Implementation, based on vendor vector math libraries (Apple vForce, MSVC SVML)
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") void prepareAVXEvaluation() const
    requires has::prepareAVXEvaluation<SrcType>
    {
        src.prepareAVXEvaluation();
        baseSIMD.avx = Expression::AVX::broadcast (base);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("fma") AVXRegister<value_type> getAVX (size_t i) const
    requires archX64 && hasSVML && has::getAVX<SrcType> && Expression::allElementTypesSame && is::realFloatNumber<value_type>
    {
        return Expression::AVX::pow (baseSIMD.avx, src.getAVX (i));
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const
    requires has::prepareSSEEvaluation<SrcType>
    {
        src.prepareSSEEvaluation();
        baseSIMD.sse = Expression::SSE::broadcast (base);
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SSERegister<value_type> getSSE (size_t i) const
    requires is::suitableForVfpOrSvmlSSERegisterFunction<value_type> && has::getSSE<SrcType> && Expression::allElementTypesSame
    {
        return Expression::SSE::pow (baseSIMD.sse, src.getSSE (i));
    }

    void prepareNeonEvaluation() const
    requires has::prepareNeonEvaluation<SrcType>
    {
        src.prepareNeonEvaluation();
        baseSIMD.neon = Expression::Neon::broadcast (base);
    }

    NeonRegister<value_type> getNeon (size_t i) const
    requires is::suitableForAccelerateNeonOp<value_type, SrcType> && Expression::allElementTypesSame
    {
        return Expression::Neon::pow (baseSIMD.neon, src.getNeon (i));
    }

private:
    mutable SIMDRegisterUnion<Expression> baseSIMD {};
};

} // namespace vctr::expressions

namespace vctr
{

/** Returns an expression that raises the elements in bases element-wise to the power of the elements in exponents.

    @ingroup Expressions
 */
    template <is::anyVctrOrExpression SrcBaseType, is::anyVctrOrExpression SrcExpType>
    constexpr auto pow (SrcBaseType&& bases, SrcExpType&& exponents)
{
    assertCommonSize (bases, exponents);
    constexpr auto extent = getCommonExtent<SrcBaseType, SrcExpType>();

    return expressions::PowVectors<extent, SrcBaseType, SrcExpType> (std::forward<SrcBaseType> (bases), std::forward<SrcExpType> (exponents));
}

/** Returns an expression that raises the base value base to the power of the elements in exponents.

    @ingroup Expressions
 */
template <is::anyVctrOrExpression Src>
constexpr auto pow (typename std::remove_cvref_t<Src>::value_type base, Src&& exponents)
{
    return expressions::PowSingleBase<extentOf<Src>, Src> (base, exponents);
}

/** Returns an expression that raises the elements in bases to the power of the exponent value.

    In case you want to raise the elements to the power of 2 or 3, better use the square or cube
    expression.

    @ingroup Expressions

    @see square
    @see cube
 */
template <is::anyVctrOrExpression Src>
constexpr auto pow (Src&& bases, typename std::remove_cvref_t<Src>::value_type exponent)
{
    return expressions::PowSingleExponent<extentOf<Src>, Src> (exponent, bases);
}

/** Evaluates base raised to the power of the source elements.

    @ingroup Expressions
    @see powConstantBaseRef
 */
template <auto base>
constexpr inline ExpressionChainBuilder<expressions::PowConstantBase, Constant<base>> powConstantBase;

/** Evaluates base raised to the power of the source elements.

    In contrast to powConstantBase, this takes a reference to a constexpr base constant. This can be used as a
    workaround for clang versions not directly accepting floating point template arguments.

    @ingroup Expressions
    @see powConstantBase
 */
template <const auto& base>
constexpr inline ExpressionChainBuilder<expressions::PowConstantBase, ConstantRef<base>> powConstantBaseRef;

/** Evaluates the source elements raised to the power of exponent.

    @ingroup Expressions
    @see powConstantExponentRef
 */
template <auto exponent>
constexpr inline ExpressionChainBuilder<expressions::PowConstantExponent, Constant<exponent>> powConstantExponent;

/** Evaluates the source elements raised to the power of exponent.

    In contrast to powConstantExponent, this takes a reference to a constexpr exponent constant. This can be used as a
    workaround for clang versions not directly accepting floating point template arguments.

    @ingroup Expressions
    @see powConstantExponent
 */
template <const auto& exponent>
constexpr inline ExpressionChainBuilder<expressions::PowConstantExponent, ConstantRef<exponent>> powConstantExponentRef;

} // namespace vctr
