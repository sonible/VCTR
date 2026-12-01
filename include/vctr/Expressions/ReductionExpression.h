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

// This concept is placed here due to dependencies on concepts found in both the ContainerAndExpressionConcepts.h
// and Traits.h. Placing it in ContainerAndExpressionConcepts.h would have caused cyclic inclusion issues
namespace vctr::is
{
/** Constrains T to be an expression chain builder that results in a reduction expression when a source of SourceType is passed to it. */
template <class T, class SourceType>
concept reductionExpressionChainBuilderForSource = expressionChainBuilder<T> && reductionExpression<ExpressionTypeForSourceType<T, SourceType>>;
}

namespace vctr::detail
{

/** Adds up the partial sums of a reduction, e.g. the SIMD register lanes and the scalar tail.

    For signed integers, the result is exact whenever the total fits into T, even if adding the partial sums as signed
    values would overflow on the way.
 */
template <class T, size_t n>
VCTR_FORCEDINLINE constexpr T sumOfPartialSums (const std::array<T, n>& sums)
{
    if constexpr (n == 1)
    {
        return sums[0];
    }
    else if constexpr (is::signedIntNumber<T>)
    {
        // The lanes accumulated their elements in another order than a sequential sum would, so adding them up as
        // signed values may overflow, which is undefined behaviour, although the total fits into T. On the hardware,
        // signed and unsigned addition are the same instruction on the same bits, wrapping around modulo 2^n. Only
        // the language rules differ: unsigned overflow is defined to wrap. The casts don't change any bits, they only
        // take the undefined behaviour out of this code path. The wrapped unsigned sum equals the total modulo 2^n,
        // and since C++20 the conversion back yields the one value of T congruent to it, which is the exact total
        // whenever it fits into T.
        using U = std::make_unsigned_t<T>;
        U total = 0;

        for (auto s : sums)
            total += U (s);

        return T (total);
    }
    else
    {
        return std::reduce (sums.begin(), sums.end());
    }
}

} // namespace vctr::detail

namespace vctr
{

/** A collection of static functions used to evaluate reduction expressions.

    You should usually not need to use this yourself, it's rather called internally
    in an ExpressionChainBuilder instance when a reduction expression terminates an
    expression chain.
 */
class ReductionExpression
{
public:
    //==============================================================================

    /** Returns the reduction result of the expression passed in.

        The implementation tries to use accelerated evaluation options if available.
     */
    template <is::reductionExpression Expression>
    VCTR_FORCEDINLINE static constexpr auto reduce (const Expression& e)
    {
        const auto s = e.size();

        // Reducing an empty vector can lead to undefined edge cases
        VCTR_ASSERT (s > 0);

        if (! std::is_constant_evaluated())
        {
            if constexpr (has::reduceVectorOp<Expression, ValueType<Expression>>)
            {
                return e.reduceVectorOp();
            }

            if constexpr (has::reduceNeonRegisterWise<Expression, ValueType<Expression>>)
            {
                return reduceNeon (e);
            }

            if constexpr (has::reduceAVXRegisterWise<Expression, ValueType<Expression>>)
            {
                if constexpr (is::realFloatNumber<ValueType<Expression>>)
                {
                    if (Config::supportedCPUInstructionSets.fma)
                        return reduceFMA (e);
                }
                else
                {
                    if (Config::supportedCPUInstructionSets.avx2)
                        return reduceAVX2 (e);
                }
            }

            if constexpr (has::reduceSSERegisterWise<Expression, ValueType<Expression>>)
            {
                if (Config::supportedCPUInstructionSets.sse4_1)
                    return reduceSSE (e);
            }
        }

        std::array<ValueType<Expression>, 1> v = { Expression::reductionResultInitValue };
        for (size_t i = 0; i < s; ++i)
            e.reduceElementWise (v[0], i);

        return e.finalizeReduction (v);
    }

private:
    //==============================================================================
    template <is::reductionExpression Expression>
    VCTR_TARGET ("avx2") static auto reduceAVX2 (const Expression& e)
    requires Config::archX64
    {
        using VType = ValueType<Expression>;
        using RType = AVXRegister<VType>;

        constexpr auto inc = RType::numElements;
        const auto n = e.size();
        const auto nSIMD = detail::previousMultipleOf<inc> (n);

        e.prepareAVXEvaluation();

        auto avxValue = RType::broadcast (Expression::reductionResultInitValue);

        size_t i = 0;
        for (; i < nSIMD; i += inc)
            e.reduceAVXRegisterWise (avxValue, i);

        alignas (Config::maxSIMDRegisterSize) std::array<VType, RType::numElements + 1> results;
        avxValue.storeAligned (results.data());
        results.back() = Expression::reductionResultInitValue;

        for (; i < n; ++i)
            e.reduceElementWise (results.back(), i);

        return e.finalizeReduction (results);
    }

    template <is::reductionExpression Expression>
    VCTR_TARGET ("fma") static auto reduceFMA (const Expression& e)
    requires Config::archX64
    {
        using VType = ValueType<Expression>;
        using RType = AVXRegister<VType>;

        constexpr auto inc = RType::numElements;
        const auto n = e.size();
        const auto nSIMD = detail::previousMultipleOf<inc> (n);

        e.prepareAVXEvaluation();

        auto avxValue = RType::broadcast (Expression::reductionResultInitValue);

        size_t i = 0;
        for (; i < nSIMD; i += inc)
            e.reduceAVXRegisterWise (avxValue, i);

        alignas (Config::maxSIMDRegisterSize) std::array<VType, RType::numElements + 1> results;
        avxValue.storeAligned (results.data());
        results.back() = Expression::reductionResultInitValue;

        for (; i < n; ++i)
            e.reduceElementWise (results.back(), i);

        return e.finalizeReduction (results);
    }

    template <is::reductionExpression Expression>
    VCTR_TARGET ("sse4.1") static auto reduceSSE (const Expression& e)
    requires Config::archX64
    {
        using VType = ValueType<Expression>;
        using RType = SSERegister<VType>;

        constexpr auto inc = RType::numElements;
        const auto n = e.size();
        const auto nSIMD = detail::previousMultipleOf<inc> (n);

        e.prepareSSEEvaluation();

        auto sseValue = RType::broadcast (Expression::reductionResultInitValue);

        size_t i = 0;
        for (; i < nSIMD; i += inc)
            e.reduceSSERegisterWise (sseValue, i);

        alignas (Config::maxSIMDRegisterSize) std::array<VType, RType::numElements + 1> results;
        sseValue.storeAligned (results.data());
        results.back() = Expression::reductionResultInitValue;

        for (; i < n; ++i)
            e.reduceElementWise (results.back(), i);

        return e.finalizeReduction (results);
    }

    template <is::reductionExpression Expression>
    static auto reduceNeon (const Expression& e)
    requires Config::archARM
    {
        using VType = ValueType<Expression>;
        using RType = NeonRegister<VType>;

        constexpr auto inc = RType::numElements;
        const auto n = e.size();
        const auto nSIMD = detail::previousMultipleOf<inc> (n);

        e.prepareNeonEvaluation();

        auto neonValue = RType::broadcast (Expression::reductionResultInitValue);

        size_t i = 0;
        for (; i < nSIMD; i += inc)
            e.reduceNeonRegisterWise (neonValue, i);

        alignas (Config::maxSIMDRegisterSize) std::array<VType, RType::numElements + 1> results;
        neonValue.store (results.data());
        results.back() = Expression::reductionResultInitValue;

        for (; i < n; ++i)
            e.reduceElementWise (results.back(), i);

        return e.finalizeReduction (results);
    }
};

} // namespace vctr
