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

namespace vctr
{
//==============================================================================
/** A pair of SIMD registers holding the real and the imaginary parts of the same block of split-complex values.

    This is what the getAVX, getSSE and getNeon member functions of a split-complex expression template return.
 */
template <class Register>
struct SplitComplexRegister
{
    /** The real parts. */
    Register re;

    /** The imaginary parts. */
    Register im;
};

/** The SplitComplexRegister type returned by getAVX of a split-complex expression with value_type T. */
template <class T>
using SplitComplexAVXRegister = SplitComplexRegister<AVXRegister<T>>;

/** The SplitComplexRegister type returned by getSSE of a split-complex expression with value_type T. */
template <class T>
using SplitComplexSSERegister = SplitComplexRegister<SSERegister<T>>;

/** The SplitComplexRegister type returned by getNeon of a split-complex expression with value_type T. */
template <class T>
using SplitComplexNeonRegister = SplitComplexRegister<NeonRegister<T>>;

namespace detail
{
/** The storage info returned by getStorageInfo of real valued expressions with a split-complex source.

    The split-complex sources are loaded unaligned and their storage is not assumed to be extended to a multiple of
    the SIMD register size.
 */
template <class T>
using SplitComplexSourceStorageInfo = StaticStorageInfo<false, false, alignof (T)>;

/** The instance of SplitComplexSourceStorageInfo returned by reference from getStorageInfo, like the real valued
    expression templates return a reference to the storage info of their sources.
 */
template <class T>
inline constexpr SplitComplexSourceStorageInfo<T> splitComplexSourceStorageInfo {};

//==============================================================================
/** The element-wise split-complex operations, shared by the scalar and SIMD implementations of the expressions.

    The scalar versions intentionally don't use the std::complex operators: Without -fcx-limited-range, multiplying
    two std::complex values invokes a library function that handles infinity and NaN cases, which is slow and gives
    results that differ from the SIMD versions.
 */
struct SplitComplexOps
{
    //==============================================================================
    // Scalar
    template <class T>
    static constexpr std::complex<T> add (std::complex<T> a, std::complex<T> b) { return { a.real() + b.real(), a.imag() + b.imag() }; }

    template <class T>
    static constexpr std::complex<T> sub (std::complex<T> a, std::complex<T> b) { return { a.real() - b.real(), a.imag() - b.imag() }; }

    template <class T>
    static constexpr std::complex<T> mul (std::complex<T> a, std::complex<T> b)
    {
        return { a.real() * b.real() - a.imag() * b.imag(), a.real() * b.imag() + a.imag() * b.real() };
    }

    /** a * conj (b) */
    template <class T>
    static constexpr std::complex<T> mulConj (std::complex<T> a, std::complex<T> b)
    {
        return { a.real() * b.real() + a.imag() * b.imag(), a.imag() * b.real() - a.real() * b.imag() };
    }

    template <class T>
    static constexpr std::complex<T> div (std::complex<T> a, std::complex<T> b)
    {
        // Dividing by the denominator rather than multiplying with its reciprocal keeps the result finite for small
        // denominators, whose reciprocal would overflow.
        const auto denominator = b.real() * b.real() + b.imag() * b.imag();
        const auto c = mulConj (a, b);
        return { c.real() / denominator, c.imag() / denominator };
    }

    /** acc + a * b */
    template <class T>
    static constexpr std::complex<T> mulAdd (std::complex<T> acc, std::complex<T> a, std::complex<T> b) { return add (acc, mul (a, b)); }

    /** acc - a * b */
    template <class T>
    static constexpr std::complex<T> mulSub (std::complex<T> acc, std::complex<T> a, std::complex<T> b) { return sub (acc, mul (a, b)); }

    template <class T>
    static constexpr std::complex<T> scale (std::complex<T> a, T s) { return { a.real() * s, a.imag() * s }; }

    template <class T>
    static constexpr std::complex<T> divByReal (std::complex<T> a, T s) { return { a.real() / s, a.imag() / s }; }

    template <class T>
    static constexpr std::complex<T> conj (std::complex<T> a) { return { a.real(), -a.imag() }; }

    template <class T>
    static constexpr T normSquared (std::complex<T> a) { return a.real() * a.real() + a.imag() * a.imag(); }

    //==============================================================================
    // AVX
    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") static SplitComplexAVXRegister<T> add (SplitComplexAVXRegister<T> a, SplitComplexAVXRegister<T> b)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        return { R::add (a.re, b.re), R::add (a.im, b.im) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") static SplitComplexAVXRegister<T> sub (SplitComplexAVXRegister<T> a, SplitComplexAVXRegister<T> b)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        return { R::sub (a.re, b.re), R::sub (a.im, b.im) };
    }

    // Note: R::fms (x, y, z) computes z - x * y
    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("fma") static SplitComplexAVXRegister<T> mul (SplitComplexAVXRegister<T> a, SplitComplexAVXRegister<T> b)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        return { R::fms (a.im, b.im, R::mul (a.re, b.re)),
                 R::fma (a.re, b.im, R::mul (a.im, b.re)) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("fma") static SplitComplexAVXRegister<T> mulConj (SplitComplexAVXRegister<T> a, SplitComplexAVXRegister<T> b)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        return { R::fma (a.re, b.re, R::mul (a.im, b.im)),
                 R::fms (a.re, b.im, R::mul (a.im, b.re)) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("fma") static SplitComplexAVXRegister<T> div (SplitComplexAVXRegister<T> a, SplitComplexAVXRegister<T> b)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        const auto denominator = R::fma (b.re, b.re, R::mul (b.im, b.im));
        const auto c = mulConj (a, b);
        return { R::div (c.re, denominator), R::div (c.im, denominator) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("fma") static SplitComplexAVXRegister<T> mulAdd (SplitComplexAVXRegister<T> acc, SplitComplexAVXRegister<T> a, SplitComplexAVXRegister<T> b)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        return { R::fms (a.im, b.im, R::fma (a.re, b.re, acc.re)),
                 R::fma (a.im, b.re, R::fma (a.re, b.im, acc.im)) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("fma") static SplitComplexAVXRegister<T> mulSub (SplitComplexAVXRegister<T> acc, SplitComplexAVXRegister<T> a, SplitComplexAVXRegister<T> b)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        return { R::fma (a.im, b.im, R::fms (a.re, b.re, acc.re)),
                 R::fms (a.im, b.re, R::fms (a.re, b.im, acc.im)) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") static SplitComplexAVXRegister<T> scale (SplitComplexAVXRegister<T> a, AVXRegister<T> s)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        return { R::mul (a.re, s), R::mul (a.im, s) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") static SplitComplexAVXRegister<T> divByReal (SplitComplexAVXRegister<T> a, AVXRegister<T> s)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        return { R::div (a.re, s), R::div (a.im, s) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("avx") static SplitComplexAVXRegister<T> conj (SplitComplexAVXRegister<T> a)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        return { a.re, R::mul (a.im, R::broadcast (T (-1))) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("fma") static AVXRegister<T> normSquared (SplitComplexAVXRegister<T> a)
    requires Config::archX64
    {
        using R = AVXRegister<T>;
        return R::fma (a.re, a.re, R::mul (a.im, a.im));
    }

    //==============================================================================
    // SSE, which has no fused multiply-add, so results may differ slightly from the AVX and Neon versions
    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SplitComplexSSERegister<T> add (SplitComplexSSERegister<T> a, SplitComplexSSERegister<T> b)
    requires Config::archX64
    {
        using R = SSERegister<T>;
        return { R::add (a.re, b.re), R::add (a.im, b.im) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SplitComplexSSERegister<T> sub (SplitComplexSSERegister<T> a, SplitComplexSSERegister<T> b)
    requires Config::archX64
    {
        using R = SSERegister<T>;
        return { R::sub (a.re, b.re), R::sub (a.im, b.im) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SplitComplexSSERegister<T> mul (SplitComplexSSERegister<T> a, SplitComplexSSERegister<T> b)
    requires Config::archX64
    {
        using R = SSERegister<T>;
        return { R::sub (R::mul (a.re, b.re), R::mul (a.im, b.im)),
                 R::add (R::mul (a.re, b.im), R::mul (a.im, b.re)) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SplitComplexSSERegister<T> mulConj (SplitComplexSSERegister<T> a, SplitComplexSSERegister<T> b)
    requires Config::archX64
    {
        using R = SSERegister<T>;
        return { R::add (R::mul (a.re, b.re), R::mul (a.im, b.im)),
                 R::sub (R::mul (a.im, b.re), R::mul (a.re, b.im)) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SplitComplexSSERegister<T> div (SplitComplexSSERegister<T> a, SplitComplexSSERegister<T> b)
    requires Config::archX64
    {
        using R = SSERegister<T>;
        const auto denominator = R::add (R::mul (b.re, b.re), R::mul (b.im, b.im));
        const auto c = mulConj (a, b);
        return { R::div (c.re, denominator), R::div (c.im, denominator) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SplitComplexSSERegister<T> mulAdd (SplitComplexSSERegister<T> acc, SplitComplexSSERegister<T> a, SplitComplexSSERegister<T> b)
    requires Config::archX64
    {
        return add (acc, mul (a, b));
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SplitComplexSSERegister<T> mulSub (SplitComplexSSERegister<T> acc, SplitComplexSSERegister<T> a, SplitComplexSSERegister<T> b)
    requires Config::archX64
    {
        return sub (acc, mul (a, b));
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SplitComplexSSERegister<T> scale (SplitComplexSSERegister<T> a, SSERegister<T> s)
    requires Config::archX64
    {
        using R = SSERegister<T>;
        return { R::mul (a.re, s), R::mul (a.im, s) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SplitComplexSSERegister<T> divByReal (SplitComplexSSERegister<T> a, SSERegister<T> s)
    requires Config::archX64
    {
        using R = SSERegister<T>;
        return { R::div (a.re, s), R::div (a.im, s) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SplitComplexSSERegister<T> conj (SplitComplexSSERegister<T> a)
    requires Config::archX64
    {
        using R = SSERegister<T>;
        return { a.re, R::mul (a.im, R::broadcast (T (-1))) };
    }

    template <class T>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister<T> normSquared (SplitComplexSSERegister<T> a)
    requires Config::archX64
    {
        using R = SSERegister<T>;
        return R::add (R::mul (a.re, a.re), R::mul (a.im, a.im));
    }

    //==============================================================================
    // Neon
    template <class T>
    static SplitComplexNeonRegister<T> add (SplitComplexNeonRegister<T> a, SplitComplexNeonRegister<T> b)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        return { R::add (a.re, b.re), R::add (a.im, b.im) };
    }

    template <class T>
    static SplitComplexNeonRegister<T> sub (SplitComplexNeonRegister<T> a, SplitComplexNeonRegister<T> b)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        return { R::sub (a.re, b.re), R::sub (a.im, b.im) };
    }

    // Note: R::fms (x, y, z) computes z - x * y
    template <class T>
    static SplitComplexNeonRegister<T> mul (SplitComplexNeonRegister<T> a, SplitComplexNeonRegister<T> b)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        return { R::fms (a.im, b.im, R::mul (a.re, b.re)),
                 R::fma (a.re, b.im, R::mul (a.im, b.re)) };
    }

    template <class T>
    static SplitComplexNeonRegister<T> mulConj (SplitComplexNeonRegister<T> a, SplitComplexNeonRegister<T> b)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        return { R::fma (a.re, b.re, R::mul (a.im, b.im)),
                 R::fms (a.re, b.im, R::mul (a.im, b.re)) };
    }

    template <class T>
    static SplitComplexNeonRegister<T> div (SplitComplexNeonRegister<T> a, SplitComplexNeonRegister<T> b)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        const auto denominator = R::fma (b.re, b.re, R::mul (b.im, b.im));
        const auto c = mulConj (a, b);
        return { R::div (c.re, denominator), R::div (c.im, denominator) };
    }

    template <class T>
    static SplitComplexNeonRegister<T> mulAdd (SplitComplexNeonRegister<T> acc, SplitComplexNeonRegister<T> a, SplitComplexNeonRegister<T> b)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        return { R::fms (a.im, b.im, R::fma (a.re, b.re, acc.re)),
                 R::fma (a.im, b.re, R::fma (a.re, b.im, acc.im)) };
    }

    template <class T>
    static SplitComplexNeonRegister<T> mulSub (SplitComplexNeonRegister<T> acc, SplitComplexNeonRegister<T> a, SplitComplexNeonRegister<T> b)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        return { R::fma (a.im, b.im, R::fms (a.re, b.re, acc.re)),
                 R::fms (a.im, b.re, R::fms (a.re, b.im, acc.im)) };
    }

    template <class T>
    static SplitComplexNeonRegister<T> scale (SplitComplexNeonRegister<T> a, NeonRegister<T> s)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        return { R::mul (a.re, s), R::mul (a.im, s) };
    }

    template <class T>
    static SplitComplexNeonRegister<T> divByReal (SplitComplexNeonRegister<T> a, NeonRegister<T> s)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        return { R::div (a.re, s), R::div (a.im, s) };
    }

    template <class T>
    static SplitComplexNeonRegister<T> conj (SplitComplexNeonRegister<T> a)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        return { a.re, R::mul (a.im, R::broadcast (T (-1))) };
    }

    template <class T>
    static NeonRegister<T> normSquared (SplitComplexNeonRegister<T> a)
    requires Config::archARM
    {
        using R = NeonRegister<T>;
        return R::fma (a.re, a.re, R::mul (a.im, a.im));
    }
};
} // namespace detail

//==============================================================================
/** The base class to every split-complex expression template.

    A split-complex expression always evaluates the real and the imaginary part of an element together: operator[]
    returns a std::complex value, getAVX / getSSE / getNeon return a SplitComplexRegister. Every source is therefore
    read once per element or SIMD block, no matter how many times its real or imaginary parts are needed.

    In contrast to the real valued expression templates, split-complex expressions hold all their sources by value.
    Split-complex containers are captured as a SplitComplexSource, which holds the data pointers and the size, and
    chained expressions are copied. All data pointers are therefore members of the expression object itself, which the
    assignment accesses through a VCTR_RESTRICT pointer, so that the compiler can keep them in registers instead of
    reloading them from memory in every iteration. A consequence is that a split-complex expression must not outlive the
    containers it reads from, and that these containers must not reallocate before the expression is evaluated.
    Containers passed as rvalues are moved into a SplitComplexOwningSource instead, see detail::makeSplitComplexOperand.

    Derive split-complex expression templates privately from this class, like real valued expression templates derive
    from ExpressionTemplateBase. The is::splitComplexExpression concept checks for this base class. See
    Expressions/AGENTS.md for the member functions a split-complex expression template has to implement.
 */
struct SplitComplexExpressionTemplateBase : Config
{
    /** Supplies the same typedefs and traits as ExpressionTemplateBase::ExpressionTypes. */
    template <class ReturnElementType, class... SrcTypes>
    using ExpressionTypes = ExpressionTemplateBase::ExpressionTypes<ReturnElementType, SrcTypes...>;

protected:
    /** The element-wise split-complex operations to implement the expressions with, see detail::SplitComplexOps. */
    using SplitComplexOps = detail::SplitComplexOps;
};
} // namespace vctr

//==============================================================================
// clang-format off

/** A helper macro to avoid repetitive boilerplate code when implementing a unary split-complex expression template
    class, which transforms one split-complex source into split-complex values.

    It expects that the expression class has a suitable value_type defined before this and that the second class
    template type name is SrcType.

    It defines the member srcName of type SrcType, an Expression type, a constructor, a size(), an
    isNotAliased (const void*, const void*) and an iterateOverRuntimeArgChain (const RuntimeArgs&) member function.

    Note that this macro contains a private and public sections and ends with the public access specifier.
 */
#define VCTR_COMMON_UNARY_SPLIT_COMPLEX_EXPRESSION_MEMBERS(ExpressionName, srcName)                                          \
private:                                                                                                                     \
    using Expression = ExpressionTypes<value_type, SrcType>;                                                                 \
    SrcType srcName;                                                                                                         \
public:                                                                                                                      \
    template <class Src>                                                                                                     \
    requires (! std::same_as<std::remove_cvref_t<Src>, ExpressionName>)                                                      \
    constexpr ExpressionName (Src&& s) : srcName (std::forward<Src> (s)) {}                                                  \
                                                                                                                             \
    constexpr size_t size() const { return srcName.size(); }                                                                 \
                                                                                                                             \
    constexpr bool isNotAliased (const void* re, const void* im) const { return srcName.isNotAliased (re, im); }             \
                                                                                                                             \
    template <size_t i, class RuntimeArgs>                                                                                   \
    constexpr void iterateOverRuntimeArgChain (const RuntimeArgs& rtArgs)                                                    \
    {                                                                                                                        \
        ::vctr::detail::tryApplyingRuntimeArgsToThisExpression<i> (rtArgs, *this);                                           \
        ::vctr::detail::tryApplyingRuntimeArgsToSrc<i + 1> (rtArgs, srcName);                                                \
    }

/** A helper macro to avoid repetitive boilerplate code when implementing a binary split-complex expression template
    class with two split-complex sources.

    It expects that the expression class has a suitable value_type defined before this, that the second class template
    type name is SrcAType and the third class template type name is SrcBType.

    It defines the members srcAName and srcBName, an Expression type, a constructor, a size() and an
    isNotAliased (const void*, const void*) member function.

    Note that this macro contains a private and public sections and ends with the public access specifier.
 */
#define VCTR_COMMON_BINARY_SPLIT_COMPLEX_EXPRESSION_MEMBERS(ExpressionName, srcAName, srcBName)                              \
private:                                                                                                                     \
    using Expression = ExpressionTypes<value_type, SrcAType, SrcBType>;                                                      \
    SrcAType srcAName;                                                                                                       \
    SrcBType srcBName;                                                                                                       \
public:                                                                                                                      \
    template <class SrcA, class SrcB>                                                                                        \
    constexpr ExpressionName (SrcA&& a, SrcB&& b) : srcAName (std::forward<SrcA> (a)), srcBName (std::forward<SrcB> (b)) {}  \
                                                                                                                             \
    constexpr size_t size() const { return srcAName.size(); }                                                                \
                                                                                                                             \
    constexpr bool isNotAliased (const void* re, const void* im) const                                                       \
    {                                                                                                                        \
        return srcAName.isNotAliased (re, im) && srcBName.isNotAliased (re, im);                                             \
    }

/** A helper macro to avoid repetitive boilerplate code when implementing a binary split-complex expression template
    class with a single value and a split-complex source.

    It expects that the expression class has a suitable value_type defined before this and that the second class
    template type name is SrcType.

    It defines the member srcName of type SrcType, the member singleName of type SingleType, an Expression type, a
    constructor taking the single value first, a size() and an isNotAliased (const void*, const void*) member function.

    Note that this macro contains a private and public sections and ends with the public access specifier.
 */
#define VCTR_COMMON_BINARY_SINGLE_SPLIT_COMPLEX_EXPRESSION_MEMBERS(ExpressionName, srcName, singleName, SingleType)          \
private:                                                                                                                     \
    using Expression = ExpressionTypes<value_type, SrcType>;                                                                 \
    SrcType srcName;                                                                                                         \
    SingleType singleName;                                                                                                   \
public:                                                                                                                      \
    template <class Src>                                                                                                     \
    constexpr ExpressionName (SingleType single, Src&& s) : srcName (std::forward<Src> (s)), singleName (single) {}           \
                                                                                                                             \
    constexpr size_t size() const { return srcName.size(); }                                                                 \
                                                                                                                             \
    constexpr bool isNotAliased (const void* re, const void* im) const { return srcName.isNotAliased (re, im); }

/** A helper macro to avoid repetitive boilerplate code when implementing a real valued expression template class (or
    one with an interleaved std::complex value_type) that has a single split-complex source.

    It expects that the expression class derives from ExpressionTemplateBase, has a suitable value_type defined before
    this and that the second class template type name is SrcType.

    It defines the member srcName of type SrcType, an Expression type, a SplitComplexOps alias like the one in
    SplitComplexExpressionTemplateBase, a constructor, a getStorageInfo(), a size(), an isNotAliased (const void*) and
    an iterateOverRuntimeArgChain (const RuntimeArgs&) member function, so that the
    class is an ordinary real valued expression template that can be assigned to the VCTR containers and chained with
    other expressions.

    Note that this macro contains a private and public sections and ends with the public access specifier.
 */
#define VCTR_COMMON_UNARY_FROM_SPLIT_COMPLEX_EXPRESSION_MEMBERS(ExpressionName, srcName)                                     \
private:                                                                                                                     \
    using Expression = ExpressionTypes<value_type, SrcType>;                                                                 \
    using SplitComplexOps = ::vctr::detail::SplitComplexOps;                                                                 \
    SrcType srcName;                                                                                                         \
public:                                                                                                                      \
    template <class Src>                                                                                                     \
    requires (! std::same_as<std::remove_cvref_t<Src>, ExpressionName>)                                                      \
    constexpr ExpressionName (Src&& s) : srcName (std::forward<Src> (s)) {}                                                  \
                                                                                                                             \
    constexpr const auto& getStorageInfo() const { return ::vctr::detail::splitComplexSourceStorageInfo<value_type>; }       \
                                                                                                                             \
    constexpr size_t size() const { return srcName.size(); }                                                                 \
                                                                                                                             \
    constexpr bool isNotAliased (const void* other) const { return srcName.isNotAliased (other, other); }                    \
                                                                                                                             \
    template <size_t i, class RuntimeArgs>                                                                                   \
    constexpr void iterateOverRuntimeArgChain (const RuntimeArgs& rtArgs)                                                    \
    {                                                                                                                        \
        ::vctr::detail::tryApplyingRuntimeArgsToThisExpression<i> (rtArgs, *this);                                           \
        ::vctr::detail::tryApplyingRuntimeArgsToSrc<i + 1> (rtArgs, srcName);                                                \
    }

// clang-format on

namespace vctr::expressions
{
//==============================================================================
/** The source expression that reads the values of a split-complex container.

    It holds the data pointers of the real and imaginary parts and the size by value, see
    SplitComplexExpressionTemplateBase for the reasoning. All split-complex expressions wrap split-complex container
    operands in a SplitComplexSource.

    @tparam extent      The extent of the viewed container.
    @tparam ElementType The const qualified real element type, e.g. const float.
 */
template <size_t extent, class ElementType>
class SplitComplexSource : SplitComplexExpressionTemplateBase
{
public:
    using value_type = std::remove_const_t<ElementType>;

    /** Creates a source that reads the values of the split-complex container c. */
    template <is::derivedFromSplitComplexBase Container>
    constexpr explicit SplitComplexSource (const Container& c)
        : re (c.real().data()),
          im (c.imag().data()),
          numElements (c.size())
    {}

    constexpr size_t size() const { return numElements; }

    constexpr bool isNotAliased (const void* otherRe, const void* otherIm) const
    {
        return otherRe != re && otherRe != im && otherIm != re && otherIm != im;
    }

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return { re[i], im[i] }; }

    //==============================================================================
    void prepareNeonEvaluation() const {}

    void prepareAVXEvaluation() const {}

    void prepareSSEEvaluation() const {}

    VCTR_FORCEDINLINE VCTR_TARGET ("avx") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && is::realFloatNumber<value_type>)
    {
        return { AVXRegister<value_type>::loadUnaligned (re + i), AVXRegister<value_type>::loadUnaligned (im + i) };
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && is::realFloatNumber<value_type>)
    {
        return { SSERegister<value_type>::loadUnaligned (re + i), SSERegister<value_type>::loadUnaligned (im + i) };
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && is::realFloatNumber<value_type>)
    {
        return { NeonRegister<value_type>::load (re + i), NeonRegister<value_type>::load (im + i) };
    }

private:
    const value_type* re;
    const value_type* im;
    size_t numElements;
};

//==============================================================================
/** The source expression that owns a split-complex container passed as an rvalue.

    Like the real valued expressions own containers passed to them as rvalues, this keeps a temporary container alive
    as long as the expression, e.g. in auto e = makeSplitComplexVector() * b. The data pointers are read from the owned
    container on every access, since moving the expression may move the storage of the container, e.g. for a
    SplitComplexArray.

    Note that copying an expression that holds a SplitComplexOwningSource copies the owned container. The assignment
    to a split-complex container evaluates the expression in place, without copying it.

    @tparam extent      The extent of the owned container.
    @tparam Container   The split-complex container type, e.g. SplitComplexVector<float>.
 */
template <size_t extent, class Container>
class SplitComplexOwningSource : SplitComplexExpressionTemplateBase
{
public:
    using value_type = typename Container::value_type;

    /** Creates a source that owns the split-complex container c. */
    constexpr explicit SplitComplexOwningSource (Container&& c)
        : container (std::move (c))
    {}

    constexpr size_t size() const { return container.size(); }

    constexpr bool isNotAliased (const void* otherRe, const void* otherIm) const
    {
        const void* re = container.real().data();
        const void* im = container.imag().data();
        return otherRe != re && otherRe != im && otherIm != re && otherIm != im;
    }

    VCTR_FORCEDINLINE constexpr std::complex<value_type> operator[] (size_t i) const { return { container.real()[i], container.imag()[i] }; }

    //==============================================================================
    void prepareNeonEvaluation() const {}

    void prepareAVXEvaluation() const {}

    void prepareSSEEvaluation() const {}

    VCTR_FORCEDINLINE VCTR_TARGET ("avx") SplitComplexAVXRegister<value_type> getAVX (size_t i) const
    requires (archX64 && is::realFloatNumber<value_type>)
    {
        return { AVXRegister<value_type>::loadUnaligned (container.real().data() + i), AVXRegister<value_type>::loadUnaligned (container.imag().data() + i) };
    }

    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") SplitComplexSSERegister<value_type> getSSE (size_t i) const
    requires (archX64 && is::realFloatNumber<value_type>)
    {
        return { SSERegister<value_type>::loadUnaligned (container.real().data() + i), SSERegister<value_type>::loadUnaligned (container.imag().data() + i) };
    }

    SplitComplexNeonRegister<value_type> getNeon (size_t i) const
    requires (archARM && is::realFloatNumber<value_type>)
    {
        return { NeonRegister<value_type>::load (container.real().data() + i), NeonRegister<value_type>::load (container.imag().data() + i) };
    }

private:
    Container container;
};
} // namespace vctr::expressions

namespace vctr::detail
{
/** Turns an operand of a split-complex operation into the type a split-complex expression stores it as.

    - Split-complex containers passed as lvalues are wrapped in a SplitComplexSource, which only holds their data
      pointers and size. The container must outlive the expression.
    - Split-complex containers passed as rvalues are moved into a SplitComplexOwningSource, so that temporaries live as
      long as the expression.
    - Split-complex expressions are copied if passed as lvalues and moved if passed as rvalues. For expressions that
      only view their sources, this copies a few pointers and sizes, and it keeps all data pointers inside the
      expression object, where the evaluation can keep them in registers. An expression that owns containers, e.g. one
      with a SplitComplexOwningSource, copies their storage when copied, so pass such expressions as rvalues.
 */
template <is::anySplitComplexVectorOrExpression Src>
constexpr auto makeSplitComplexOperand (Src&& src)
{
    if constexpr (is::derivedFromSplitComplexBase<Src>)
    {
        using Container = std::remove_cvref_t<Src>;

        if constexpr (std::is_lvalue_reference_v<Src>)
            return expressions::SplitComplexSource<extentOf<Container>, const typename Container::value_type> (src);
        else
            return expressions::SplitComplexOwningSource<extentOf<Container>, Container> (Container (std::forward<Src> (src)));
    }
    else
    {
        return std::remove_cvref_t<Src> (std::forward<Src> (src));
    }
}

/** The type an operand of type Src is stored as in a split-complex expression. */
template <class Src>
using SplitComplexOperandType = decltype (makeSplitComplexOperand (std::declval<Src>()));

/** Creates the split-complex expression ExpressionType from the operands, see makeSplitComplexOperand. */
template <template <size_t, class...> class ExpressionType, class... Srcs>
constexpr auto makeSplitComplexExpressionFromOperands (Srcs&&... srcs)
{
    constexpr auto extent = getCommonExtent<Srcs...>();
    return ExpressionType<extent, SplitComplexOperandType<Srcs>...> (makeSplitComplexOperand (std::forward<Srcs> (srcs))...);
}

/** Creates the split-complex expression ExpressionType from a single value and an operand. */
template <template <size_t, class...> class ExpressionType, class Single, class Src>
constexpr auto makeSplitComplexExpressionFromSingleAndOperand (Single single, Src&& src)
{
    return ExpressionType<extentOf<Src>, SplitComplexOperandType<Src>> (single, makeSplitComplexOperand (std::forward<Src> (src)));
}
} // namespace vctr::detail
