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

namespace vctr::detail
{

// clang-format off
template <class T>
struct AnyVctr : std::false_type {};

template <class T, template <class> class A>
struct AnyVctr<Vector<T, A>> : std::true_type {};

template <class T>
struct AnyVctr<OwnedVector<T>> : std::true_type {};

template <class T, size_t e, size_t s>
struct AnyVctr<Array<T, e, s>> : std::true_type {};

template <class T, size_t e>
struct AnyVctr<OwnedArray<T, e>> : std::true_type {};

template <class T, size_t n, class S>
struct AnyVctr<Span<T, n, S>> : std::true_type {};

template <class E, class S, size_t e, class I>
struct AnyVctr<VctrBase<E, S, e, I>> : std::true_type {};

template <class T>
struct IsVector : std::false_type {};

template <class T, template <class> class A>
struct IsVector<Vector<T, A>> : std::true_type {};

template <class T>
struct IsSpan : std::false_type {};

template <class T, size_t n, class S>
struct IsSpan<Span<T, n, S>> : std::true_type {};

template <class T>
struct IsStdArray : std::false_type {};

template <class T, size_t e>
struct IsStdArray<std::array<T, e>> : std::true_type {};

template <class T>
struct IsStdSpan : std::false_type {};

template <class T, size_t e>
struct IsStdSpan<std::span<T, e>> : std::true_type {};

template <class T>
struct IsExpressionChainBuilder : std::false_type {};

template <template <size_t, class...> class ExpressionType, class RuntimeArgs, class... AdditionalParameters>
struct IsExpressionChainBuilder<ExpressionChainBuilderWithRuntimeArgs<ExpressionType, RuntimeArgs, AdditionalParameters...>> : std::true_type {};
// clang-format on

} // namespace vctr::detail

namespace vctr::has
{

/** Constrains a type to have a member function prepareNeonEvaluation() const. */
template <class T>
concept prepareNeonEvaluation = requires (const T& t) { t.prepareNeonEvaluation(); };

/** Constrains a type to have a member function getNeon (size_t) const. */
template <class T>
concept getNeon = requires (const T& t, size_t i) { t.getNeon (i); };

/** Constrains a type to have a member function prepareAVXEvaluation() const. */
template <class T>
concept prepareAVXEvaluation = requires (const T& t) { t.prepareAVXEvaluation(); };

/** Constrains a type to have a member function getAVX (size_t) const. */
template <class T>
concept getAVX = requires (const T& t, size_t i) { t.getAVX (i); };

/** Constrains a type to have a member function prepareSSEEvaluation() const. */
template <class T>
concept prepareSSEEvaluation = requires (const T& t) { t.prepareSSEEvaluation(); };

/** Constrains a type to have a member function getSSE (size_t) const. */
template <class T>
concept getSSE = requires (const T& t, size_t i) { t.getSSE (i); };

/** Constrains a type to have a non const operator[] overload taking a size_t argument. */
template <class T>
concept indexOperator = requires (T& t) { t[size_t()]; };

/** Constrains a type to have a const operator[] overload taking a size_t argument. */
template <class T>
concept constIndexOperator = requires (const T& t) { t[size_t()]; };

/** Constrains a type to have a member function evalNextVectorOpInExpressionChain (value_type*) const. */
template <class T, class DstType>
concept evalNextVectorOpInExpressionChain = requires (const T& t, DstType* d) { t.evalNextVectorOpInExpressionChain (d); } && std::same_as<DstType, typename std::remove_cvref_t<T>::value_type>;

/** Constrains a type to have a member function reduceElementWise() const that takes a ValueType& and size_t argument. */
template <class T, class ValueType>
concept reduceElementWise = requires (const T&t, ValueType& v) { t.reduceElementWise (v, size_t()); };

/** Constrains a type to have a member function reduceVectorOp() const that returns a DstType value. */
template <class T, class DstType>
concept reduceVectorOp = requires (const T& t) { { t.reduceVectorOp() } -> std::same_as<DstType>; };

/** Constrains a type to have a member function reduceNeonRegisterWise (NeonRegister<SrcDstType>&, size_t) const. */
template <class T, class SrcDstType>
concept reduceNeonRegisterWise = requires (const T& t, NeonRegister<SrcDstType>& sd, size_t s) { t.reduceNeonRegisterWise (sd, s); };

/** Constrains a type to have a member function reduceAVXRegisterWise (AVXRegister<SrcDstType>&, size_t) const. */
template <class T, class SrcDstType>
concept reduceAVXRegisterWise = requires (const T& t, AVXRegister<SrcDstType>& sd, size_t s) { t.reduceAVXRegisterWise (sd, s); };

/** Constrains a type to have a member function reduceSSERegisterWise (SSERegister<SrcDstType>&, size_t) const. */
template <class T, class SrcDstType>
concept reduceSSERegisterWise = requires (const T& t, SSERegister<SrcDstType>& sd, size_t s) { t.reduceSSERegisterWise (sd, s); };

/** Constrains a type to have a member function data() const */
template <class T>
concept data = requires (const T& t) { t.data(); };

/** Constrains a type to have a member function data() const returning a pointer convertible to const ElementType*. */
template <class T, class ElementType>
concept dataWithElementType = requires (const T& t) { { t.data() } -> std::convertible_to<const ElementType*>; };

/** Constrains a type to have a member function size() const. */
template <class T>
concept size = requires (const T& t, size_t i) { i = t.size(); };

/** Constrains a type to both, a member function size() const and data() const. */
template <class T>
concept sizeAndData = size<T> && data<T>;

/** Constrains a type to both, a member function size() const and data() const returning a pointer convertible to ElementType*. */
template <class T, class ElementType>
concept sizeAndDataWithElementType = size<T> && dataWithElementType<T, ElementType>;

/** Constrains a type to have a member function begin() or begin() const. */
template <class T>
concept begin = requires (T& t) { *t.begin(); } || requires (const T& t) { *t.begin(); };

/** Constrains a type to have a member function end() or end() const. */
template <class T>
concept end = requires (T& t) { *t.end(); } || requires (const T& t) { *t.begin(); };

/** Constrains a type to have a function resize (size_t). */
template <class T>
concept resize = requires (T& t, size_t n) { t.resize (n); };

/** Constrains a type to have a function getStorageInfo() const */
template <class T>
concept getStorageInfo = requires (const T& t) { t.getStorageInfo(); };

/** Constrains a type to have a function isNotAliased (const void*) const */
template <class T>
concept isNotAliased = requires (const T& t, bool r, const void* o) { r = t.isNotAliased (o); };

/** Constrains a type to have a function iterateOverRuntimeArgChain<size_t> (RuntimeArgs) */
template <class T, size_t i, class RuntimeArgs>
concept iterateOverRuntimeArgChain = requires (T& t, const RuntimeArgs& r) { t.template iterateOverRuntimeArgChain<i, RuntimeArgs> (r); };

/** Constrains a type to have a function applyRuntimeArgs (const Args&...) */
template <class T, class... Args>
concept applyRuntimeArgs = requires (T& t, const Args&... args) { t.applyRuntimeArgs (args...); };

} // namespace vctr::has

namespace vctr::detail
{
/** Special flags for platform vector op related concepts below.

    If IPP is available on macOS, we might have situations where both, IPP and Apple Accelerate
    can offer similar operations for a certain operation. In that case the flag marks if we want
    to prefer the one or the other.

    @see isPreferredVectorOp for details.
 */
enum PlatformVectorOpPreference
{
    dontPreferIfIppAndAccelerateAreAvailable,
    preferIfIppAndAccelerateAreAvailable
};

/** Resolves the Apple Accelerate vs. Intel IPP tie-break for a single platform vector op concept.

    Apple Accelerate and Intel IPP backed implementations should each be gated by their own concept
    (e.g. is::suitableForAccelerate... and is::suitableForIpp...), which additionally require
    Config::platformApple resp. Config::hasIPP. isPreferredVectorOp only comes into play to decide the
    outcome for the one platform where *both* backends can be linked at the same time, namely macOS on
    x86_64 with Intel IPP linked. On every other platform there is no conflict to resolve, so the concept
    simply evaluates to `true` and lets the caller's own Config::platformApple / Config::hasIPP guard decide.

    An expression that implements both an Accelerate and an IPP backed evalNextVectorOpInExpressionChain
    for the same operation usually passes dontPreferIfIppAndAccelerateAreAvailable to its Accelerate concept
    and (the default) preferIfIppAndAccelerateAreAvailable to its IPP concept, so that IPP wins whenever
    both are available. This is desirable in most cases since IPP implementations seem to outperform Accelerate.
    In special cases where the opposite is to be expected, the arguments can be flipped. An expression that only
    implements one of the two backends should leave pref at its default so that backend stays enabled on every
    platform it supports, independent of the other backend's availability.

    Resulting enablement per platform/config, assuming the pref is passed as described above:

    | arch  | IPP linked | OS    | Accelerate enabled | IPP enabled |
    |-------|------------|-------|---------------------|-------------|
    | x64   | no         | macOS | yes                 | no          |
    | x64   | no         | other | no                  | no          |
    | x64   | yes        | macOS | no                  | yes         |
    | x64   | yes        | other | no                  | yes         |
    | ARM64 | no*        | macOS | yes                 | no          |
    | ARM64 | no*        | other | no                  | no          |

    * There is no IPP build for ARM64, so Config::hasIPP is always false there.
 */
template <PlatformVectorOpPreference pref>
concept isPreferredVectorOp = (! (Config::hasIPP && Config::platformApple)) || (pref == preferIfIppAndAccelerateAreAvailable);
} // namespace vctr::detail

namespace vctr::is
{

// clang-format off

/** Constrains a type to be any derived instance of VctrBase. */
template <class T>
concept anyVctr = detail::AnyVctr<std::remove_cvref_t<T>>::value;

/** Constrains a type to be any derived instance of VctrBase with a certain value_type. */
template <class T, class V>
concept anyVctrWithValueType = anyVctr<T> && std::same_as<typename std::remove_cvref_t<T>::value_type, V>;

/** Constrains a type to be any derived instance of VctrBase with a value_type to represent a real valued floating point number. */
template <class T>
concept anyVctrWithRealFloatValueType = anyVctr<T> && realFloatNumber<typename T::value_type>;

/** Constrains a type to be any derived instance of VctrBase with a value_type to represent a complex valued floating point number (e.g. std::complex<float> or std::complex<double>). */
template <class T>
concept anyVctrWithComplexFloatValueType = anyVctr<T> && complexFloatNumber<typename T::value_type>;

/** Constrains a type to be an expression template. */
template <class T>
concept expression = has::getStorageInfo<T> && has::size<T> && has::isNotAliased<T> && ! anyVctr<T>;

/** Constrains a type to be an expression template with a certain value_type. */
template <class T, class V>
concept expressionWithValueType = expression<T> && std::same_as<typename std::remove_cvref_t<T>::value_type, V>;

/** Constrains a type to be an expression chain builder. */
template <class T>
concept expressionChainBuilder = detail::IsExpressionChainBuilder<std::remove_cvref_t<T>>::value;

/** Constrains a type to either be an expression template or any derived instance of VctrBase. */
template <class T>
concept anyVctrOrExpression = expression<std::remove_cvref_t<T>> || anyVctr<std::remove_cvref_t<T>>;

/** Constrains a type to be any instance of std::array. */
template <class T>
concept stdArray = detail::IsStdArray<T>::value;

/** Constrains a type to be any instance of std::span. */
template <class T>
concept stdSpan = detail::IsStdSpan<T>::value;

/** Constrains a type to be a view rather than an owning container. True for vctr::Span and std::span */
template <class T>
concept view = detail::IsSpan<T>::value || detail::IsStdSpan<T>::value;

/** Constrains a type to be any instance of vctr::Vector (not std::vector). */
template <class T>
concept vctrVector = detail::IsVector<T>::value;

//==============================================================================
/** Constrains a type to be an expression template that defines evalNextVectorOpInExpressionChain for DstType. */
template <class T, class DstType>
concept expressionWithEvalVectorOp = expression<T> && has::evalNextVectorOpInExpressionChain<T, DstType>;

//==============================================================================
/** A combined concept to check if Apple Accelerate vpf functions are suitable to work on SSE registers. */
template <class DstType, class... Sources>
concept suitableForAccelerateSSEOp = Config::platformApple && Config::archX64 && std::same_as<float, DstType> && (has::getSSE<Sources> && ...);

/** A combined concept to check if Apple Accelerate vpf functions are suitable to work on Neon registers. */
template <class DstType, class... Sources>
concept suitableForAccelerateNeonOp = Config::platformApple && Config::archARM && std::same_as<float, DstType> && (has::getNeon<Sources> && ...);

/** A combined concept to check if Apple Accelerate is a suitable option for a real valued floating point vector operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateRealFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::platformApple && has::evalNextVectorOpInExpressionChain<Src, DstType> && realFloatNumber<DstType>;

/** A combined concept to check if Apple Accelerate is a suitable option for a complex valued floating point vector operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateComplexFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::platformApple && has::evalNextVectorOpInExpressionChain<Src, DstType> && complexFloatNumber<DstType>;

/** A combined concept to check if Apple Accelerate is a suitable option for a real or complex valued floating point vector operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateRealOrComplexFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::platformApple && has::evalNextVectorOpInExpressionChain<Src, DstType> && (realFloatNumber<DstType> || complexFloatNumber<DstType>);

/** A combined concept to check if Apple Accelerate is a suitable option for a floating point vector operation that transforms a complex vector into a real one. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateComplexToRealFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::platformApple && anyVctr<Src> && complexFloatNumber<typename std::remove_cvref_t<Src>::value_type> && realFloatNumber<DstType>;

/** A combined concept to check if Apple Accelerate is a suitable option for a floating point vector operation that transforms a real vector into a complex one. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateRealToComplexFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::platformApple && anyVctr<Src> && realFloatNumber<typename std::remove_cvref_t<Src>::value_type> && complexFloatNumber<DstType>;

/** A combined concept to check if Apple Accelerate is a suitable option for a vector operation that transforms an integer vector into a floating point one. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateRealIntToFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::platformApple && has::evalNextVectorOpInExpressionChain<Src, typename std::remove_cvref_t<Src>::value_type> && realFloatNumber<DstType> && intNumber<typename std::remove_cvref_t<Src>::value_type>;

/** A combined concept to check if Apple Accelerate is a suitable option for a floating point vector reduction operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateRealFloatVectorReductionOp = detail::isPreferredVectorOp<pref> && Config::platformApple && has::data<Src> && realFloatNumber<DstType>;

/** A combined concept to check if Apple Accelerate is a suitable option for a real or complex valued floating point vector reduction operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateRealOrComplexFloatVectorReductionOp = detail::isPreferredVectorOp<pref> && Config::platformApple && has::data<Src> && (realFloatNumber<DstType> || complexFloatNumber<DstType>);
//==============================================================================
/** A combined concept to check if Intel IPP is a suitable option for a real valued floating point vector operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppRealFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && has::evalNextVectorOpInExpressionChain<Src, DstType> && realFloatNumber<DstType>;

/** A combined concept to check if Intel IPP is a suitable option for a real valued singed int32 vector operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppRealSingedInt32VectorOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && has::evalNextVectorOpInExpressionChain<Src, DstType> && std::same_as<int32_t, DstType>;

/** A combined concept to check if Intel IPP is a suitable option for a complex valued floating point vector operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppComplexFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && has::evalNextVectorOpInExpressionChain<Src, DstType> && complexFloatNumber<DstType>;

/** A combined concept to check if Intel IPP is a suitable option for a real or complex valued floating point vector operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppRealOrComplexFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && has::evalNextVectorOpInExpressionChain<Src, DstType> && (realFloatNumber<DstType> || complexFloatNumber<DstType>);

/** A combined concept to check if Intel IPP is a suitable option for a floating point vector operation that transforms a complex vector into a real one. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppComplexToRealFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && anyVctr<Src> && complexFloatNumber<typename std::remove_cvref_t<Src>::value_type> && realFloatNumber<DstType>;

/** A combined concept to check if Intel IPP is a suitable option for a floating point vector operation that transforms a real vector into a complex one. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppRealToComplexFloatVectorOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && anyVctr<Src> && realFloatNumber<typename std::remove_cvref_t<Src>::value_type> && complexFloatNumber<DstType>;

/** A combined concept to check if Intel IPP is a suitable option for a floating point vector reduction operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppRealFloatVectorReductionOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && has::data<Src> && realFloatNumber<DstType>;

/** A combined concept to check if Intel IPP is a suitable option for a real or complex floating point vector reduction operation. */
template <class Src, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppRealOrComplexFloatVectorReductionOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && has::data<Src> && (realFloatNumber<DstType> || complexFloatNumber<DstType>);

//==============================================================================
/** Constrains two source types to be suitable for a an aliasing-free binary vector operation using platform vector ops. */
template <class SrcA, class SrcB, class DstType>
concept suitableForBinaryVectorOp = ((expressionWithEvalVectorOp < SrcA, DstType > && anyVctr < SrcB >) ||
                                     (anyVctr<SrcA> && expressionWithEvalVectorOp < SrcB, DstType >) ||
                                     (anyVctr<SrcA> && anyVctr<SrcB>)) &&
                                    std::same_as<typename std::remove_cvref_t<SrcA>::value_type, typename std::remove_cvref_t<SrcB>::value_type>;

//==============================================================================
/** A combined concept to check if Apple Accelerate is a suitable option for a real valued floating point binary vector operation. */
template <class SrcA, class SrcB, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateRealFloatBinaryVectorOp = detail::isPreferredVectorOp<pref> && Config::platformApple && suitableForBinaryVectorOp<SrcA, SrcB, DstType> && realFloatNumber<DstType>;

/** A combined concept to check if Apple Accelerate is a suitable option for a complex valued floating point binary vector operation. */
template <class SrcA, class SrcB, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateComplexFloatBinaryVectorOp = detail::isPreferredVectorOp<pref> && Config::platformApple && suitableForBinaryVectorOp<SrcA, SrcB, DstType> && complexFloatNumber<DstType>;

/** A combined concept to check if Apple Accelerate is a suitable option for a real or complex valued floating point binary vector operation. */
template <class SrcA, class SrcB, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForAccelerateRealOrComplexComplexFloatBinaryVectorOp = detail::isPreferredVectorOp<pref> && Config::platformApple && suitableForBinaryVectorOp<SrcA, SrcB, DstType> && (realFloatNumber<DstType> || complexFloatNumber<DstType>);

//==============================================================================
/** A combined concept to check if Intel IPP is a suitable option for a real valued floating point binary vector operation. */
template <class SrcA, class SrcB, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppRealFloatBinaryVectorOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && suitableForBinaryVectorOp<SrcA, SrcB, DstType> && realFloatNumber<DstType>;

/** A combined concept to check if Intel IPP is a suitable option for a complex valued floating point binary vector operation. */
template <class SrcA, class SrcB, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppComplexFloatBinaryVectorOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && suitableForBinaryVectorOp<SrcA, SrcB, DstType> && complexFloatNumber<DstType>;

/** A combined concept to check if Intel IPP is a suitable option for a real or complex valued floating point binary vector operation. */
template <class SrcA, class SrcB, class DstType, detail::PlatformVectorOpPreference pref = detail::preferIfIppAndAccelerateAreAvailable>
concept suitableForIppRealOrComplexComplexFloatBinaryVectorOp = detail::isPreferredVectorOp<pref> && Config::hasIPP && suitableForBinaryVectorOp<SrcA, SrcB, DstType> && (realFloatNumber<DstType> || complexFloatNumber<DstType>);

/** A combined concept if one of the similar named Apple Accelerate VFP or Intel SVML backed member functions of SSERegister can be used with the given value type. */
template <class ValueType>
concept suitableForVfpOrSvmlSSERegisterFunction = Config::archX64 && ((Config::platformApple && std::same_as<float, ValueType>) || (Config::hasSVML && realFloatNumber<ValueType>));

//==============================================================================
/** Constrains a type to supply a data and size function, an index operator and define a trivially copyable value_type. */
template <class T>
concept triviallyCopyableWithDataAndSize = has::sizeAndDataWithElementType<T, typename T::value_type> && has::constIndexOperator<T> && triviallyCopyable<typename T::value_type>;

/** Constrains a type to supply begin and end functions and to not satisfy triviallyCopyableWithDataAndSize. */
template <class T>
concept iteratorCopyable = has::begin<T> && has::end<T> && ! triviallyCopyableWithDataAndSize<T>;

/** Constrains the type to be suitable for initializing a single element Vctr with a given ElementType, that is,
    ElementType is constructible from T and T is no expression.
 */
template <class T, class ElementType>
concept suitableInitializerForElementType = std::constructible_from<ElementType, std::remove_cvref_t<T>> && ! expression<T>;

/** Constrains the type to be a function suitable for initializing the nth element of a Vctr, that is,
    it returns an element for a given index passed as size_t argument.
 */
template <class T>
concept suitableInitializerFunction = std::invocable<T, size_t> && ! std::same_as<void, std::invoke_result_t<T, size_t>>;

/** Constrains the type to be a function suitable for initializing the nth element of a Vctr with a given ElementType,
    that is, it returns an element for a given index passed as size_t argument.
 */
template <class T, class ElementType>
concept suitableInitializerFunctionForElementType = suitableInitializerFunction<T> && std::constructible_from<ElementType, std::invoke_result_t<T, size_t>>;

/** Constrains the type to be an input iterator with a value type suitable to construct an ElementType. */
template <class T, class ElementType>
concept inputIteratorToConstructValuesOfType = std::input_iterator<T> && std::constructible_from<ElementType, std::iter_value_t<T>>;

/** Constrains the type to be a contiguous iterator with a value type same as ElementType. */
template <class T, class ElementType>
concept contiguousIteratorWithValueTypeSameAs = std::contiguous_iterator<T> && std::same_as<ElementType, std::iter_value_t<T>>;

/** Constrains the type to be a suitable storage info type.

    @see StorageInfo
 */
template <class T>
concept storageInfo = requires (const T& info, size_t a, bool b) { a = T::memberAlignment; b = info.dataIsSIMDAligned; b = info.hasSIMDExtendedStorage; };

template <class T>
concept reductionExpression = requires (const T& t, typename T::value_type v, size_t i) { v = T::reductionResultInitValue; t.reduceElementWise (v, i); };

// clang-format on

} // namespace vctr::is

namespace vctr::are
{

/** Constrains a pack of types to be no expression templates. */
template <class... T>
concept noExpressionTemplates = (! is::expression<T> && ...);

} // namespace vctr::are

namespace vctr
{
// Forward declaration, needed by the concept below which is in turn needed by the assignment operators of the VCTR
// containers. Defined in Containers/SplitComplex.h.
template <is::anyVctrWithRealFloatValueType ContainerTypeParam>
class SplitComplexBase;

// Forward declaration, needed by the concept below. Defined in Expressions/SplitComplex/SplitComplexExpressionTemplate.h.
struct SplitComplexExpressionTemplateBase;

namespace expressions
{
// Forward declaration, needed by ExpressionChainBuilder. Defined in Expressions/SplitComplex/SplitComplexExpressionTemplate.h.
template <size_t extent, class ElementType>
class SplitComplexSource;

// Forward declaration, needed by ExpressionChainBuilder. Defined in Expressions/SplitComplex/SplitComplexExpressionTemplate.h.
template <size_t extent, class Container>
class SplitComplexOwningSource;
} // namespace expressions
} // namespace vctr

namespace vctr::is
{

/** Evaluates to true if T derives from a specialization of SplitComplexBase. */
template <class T>
concept derivedFromSplitComplexBase = requires (T& d) { [] <class ContainerType> (const SplitComplexBase<ContainerType>&) {} (d); };

/** Evaluates to true if T is a split-complex expression template, which is a class derived from
    SplitComplexExpressionTemplateBase.

    Split-complex expression templates usually derive privately from their base class, like the real valued expression
    templates do. std::is_base_of ignores the access, in contrast to std::derived_from.
 */
template <class T>
concept splitComplexExpression = std::is_base_of_v<SplitComplexExpressionTemplateBase, std::remove_cvref_t<T>>;

/** Evaluates to true if T is a split-complex container or split-complex expression. */
template <class T>
concept anySplitComplexVectorOrExpression = derivedFromSplitComplexBase<T> || splitComplexExpression<T>;

/** Constrains a type to be a VCTR split-complex container or view with parts of type ValueType, e.g. vctr::SplitComplexArray<ValueType, N>. */
template <class T, class ValueType>
concept splitComplexWithValueType = derivedFromSplitComplexBase<T> && std::same_as<typename std::remove_cvref_t<T>::value_type, ValueType>;    

} // namespace vctr::is
