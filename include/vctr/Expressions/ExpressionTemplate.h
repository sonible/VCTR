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

namespace vctr
{

namespace detail
{
/** The common type of First and Rest according to std::common_type, or First if there is none.

    std::common_type has no type for class types with ambiguous conversions, e.g. a type that can be constructed from
    a float and also converts to a float, like juce::var. ExpressionTypes uses this, so that expressions with such
    element types, e.g. transformedByStaticCastTo<juce::var> << floatVector, can still instantiate it.
 */
template <class First, class... Rest>
struct CommonTypeOrFirst
{
    using type = First;
};

template <class First, class... Rest>
requires requires { typename std::common_type<First, Rest...>::type; }
struct CommonTypeOrFirst<First, Rest...>
{
    using type = std::common_type_t<First, Rest...>;
};
} // namespace detail

/** The base class to every expression template.

    You should derive any expression template from this class. It supplies some handy
    typedefs and traits which are defined in the ExpressionTypes struct template. To
    use it, add a private typedef to your expression template class like

    @code
    using Expression = ExpressionTypes<ReturnElementType, SrcAType, SrcBType>;
    @endcode
 */
struct ExpressionTemplateBase : Config
{
    /** Supplies some handy typedefs and traits needed when implementing expression templates. */
    template <class ReturnElementType, class... SrcTypes>
    struct ExpressionTypes
    {
        /** Some common traits you want to check when constraining expression template functions */
        template <class T>
        struct ElementTraits
        {
            using Type = T;

            static constexpr auto isRealFloat = is::realFloatNumber<Type>;

            static constexpr auto isSigned = std::is_signed_v<Type>;

            static constexpr auto isUnsigned = std::is_unsigned_v<Type>;

            static constexpr auto isInt = std::is_integral_v<Type>;

            static constexpr auto isSignedInt = isSigned & isInt;

            static constexpr auto isComplexFloat = is::complexFloatNumber<Type>;

            static constexpr auto isInt32 = std::same_as<int32_t, Type>;

            static constexpr auto isUint32 = std::same_as<uint32_t, Type>;

            static constexpr auto isInt64 = std::same_as<int64_t, Type>;

            static constexpr auto isUint64 = std::same_as<uint64_t, Type>;

            static constexpr auto isFloat = std::same_as<float, Type>;

            static constexpr auto isDouble = std::same_as<double, Type>;
        };

        /** The common type for all source element types along with its traits.

            If the source element types have no common type, this is the first source element type.
         */
        using CommonSrcElement = ElementTraits<typename detail::CommonTypeOrFirst<std::remove_const_t<ValueType<SrcTypes>>...>::type>;

        /** The common type for all source element types and the return type along with its traits.

            If they have no common type, this is the return type, e.g. for transformedByStaticCastTo<juce::var>.
         */
        using CommonElement = ElementTraits<typename detail::CommonTypeOrFirst<ReturnElementType, typename CommonSrcElement::Type>::type>;

        /** Indicates if all source element types and the return types are same */
        static constexpr auto allElementTypesSame = are::same<ReturnElementType, std::remove_const_t<ValueType<SrcTypes>>...>;

        //==============================================================================
        /** The NeonRegister type for the common element type */
        using Neon = NeonRegister<typename CommonElement::Type>;

        /** The NeonRegister type for the common source element type */
        using NeonSrc = NeonRegister<typename CommonSrcElement::Type>;

        /** The NeonRegister type for the common return element type */
        using NeonRet = NeonRegister<ReturnElementType>;

        //==============================================================================
        /** The AVXRegister type for the common element type */
        using AVX = AVXRegister<typename CommonElement::Type>;

        /** The AVXRegister type for the common source element type */
        using AVXSrc = AVXRegister<typename CommonSrcElement::Type>;

        /** The AVXRegister type for the common return element type */
        using AVXRet = AVXRegister<ReturnElementType>;

        //==============================================================================
        /** The SSERegister type for the common element type */
        using SSE = SSERegister<typename CommonElement::Type>;

        /** The SSERegister type for the common source element type */
        using SSESrc = SSERegister<typename CommonSrcElement::Type>;

        /** The SSERegister type for the common return element type */
        using SSERet = SSERegister<ReturnElementType>;

        //==============================================================================
        /** The platform_vec_ops::AppleAccelerate type for the common element type */
        using Accelerate = platform_vec_ops::AppleAccelerate<typename CommonElement::Type>;

        /** The platform_vec_ops::IntelIPP type for the common element type */
        using IPP = platform_vec_ops::IntelIPP<typename CommonElement::Type>;
    };

    /** Helper template to define a union of all supported SIMD types. Especially useful for space efficient scratch registers kept as members. */
    template <class ExpressionTypes>
    union SIMDRegisterUnion
    {
        typename ExpressionTypes::NeonSrc neon;
        typename ExpressionTypes::SSESrc sse;
        typename ExpressionTypes::AVXSrc avx;
    };
};

namespace detail
{

template <size_t i, class RuntimeArgs, class Expression>
requires is::expression<Expression> || is::splitComplexExpression<Expression>
constexpr void tryApplyingRuntimeArgsToThisExpression (const RuntimeArgs& args, Expression& e)
{
    if constexpr (RuntimeArgs::template hasValue<i>())
    {
        std::apply ([&] (const auto&... args)
                    {
                        static_assert (has::applyRuntimeArgs<Expression, decltype (args)...>,
                                       "The expression does not implement a applyRuntimeArgs overload that matches the argument types passed.");
                        e.applyRuntimeArgs (args...);
                    }, args.template get<i>());
    }
    else if constexpr (has::applyRuntimeArgs<Expression>)
    {
        // Some expressions need to initialize runtime values that depend on their source before every
        // evaluation rather than being injected as external arguments (see e.g. NormalizeSum).
        e.applyRuntimeArgs();
    }
}

template <size_t i, class RuntimeArgs, class Src>
requires is::anyVctrOrExpression<Src> || is::anySplitComplexVectorOrExpression<Src>
constexpr void tryApplyingRuntimeArgsToSrc (const RuntimeArgs& args, Src& src)
{
    if constexpr (has::iterateOverRuntimeArgChain<Src, i, RuntimeArgs> && i < RuntimeArgs::size())
        src.template iterateOverRuntimeArgChain<i> (args);
}

template <class A, class B, auto op>
struct CommonVecExpressionType
{
    using type = decltype (op (std::declval<A>(), std::declval<B>()));
};

template <class A, std::common_with<A> B, auto op>
struct CommonVecExpressionType<A, B, op> : std::common_type<A, B> {};

} // namespace detail

/** Used to figure out the value_type for binary vector-vector operations.

    The op template should be a function that calls the binary operation implemented
    by the expression.
 */
template <class A, class B, auto op>
using CommonVecExpressionType = typename detail::CommonVecExpressionType<A, B, op>::type;

/** Derives the type of the expression that is created when prepending an expression chain builder with a certain source.

    This is especially useful when writing generic code that has to derive the type of an expression before
    actually instantiating it by prepending an expression chain builder instance with a container instance.
 */
template <is::expressionChainBuilder ChainBuilder, is::anyVctrOrExpression SourceType>
using ExpressionTypeForSourceType = typename ChainBuilder::template Expression<extentOf<SourceType>, SourceType>;

} // namespace vctr

/** A helper macro to avoid repetitive boilerplate code when implementing a unary expression template class.

    It expects that the expression class has a suitable value_type defined before this, that the second
    class template type name is SrcType and that there is a private member SrcType src.

    It defines the member srcName of type SrcType, an Expression type, a constructor, a getStorageInfo(),
    a size(), an isNotAliased (const void*) and a iterateOverRuntimeArgChain (const RuntimeArgs&) member
    function according to the expression template conventions.

    Note that this macro contains a private and public sections and ends with the public access specifier.
    Therefore all code following this macro will be in the public section if not explicitly specified
    differently.
 */
// clang-format off
#define VCTR_COMMON_UNARY_EXPRESSION_MEMBERS(ExpressionName, srcName)                              \
private:                                                                                           \
    using Expression = ExpressionTypes<value_type, SrcType>;                                       \
    SrcType srcName;                                                                               \
public:                                                                                            \
                                                                                                   \
    template <class Src>                                                                           \
    constexpr ExpressionName (Src&& s) : srcName (std::forward<Src> (s)) {}                        \
                                                                                                   \
    constexpr const auto& getStorageInfo() const { return srcName.getStorageInfo(); }              \
                                                                                                   \
    constexpr size_t size() const { return srcName.size (); }                                      \
                                                                                                   \
    constexpr bool isNotAliased (const void* other) const { return srcName.isNotAliased (other); } \
                                                                                                   \
    template <size_t i, class RuntimeArgs>                                                         \
    constexpr void iterateOverRuntimeArgChain (const RuntimeArgs& rtArgs)                          \
    {                                                                                              \
        tryApplyingRuntimeArgsToThisExpression<i> (rtArgs, *this);                                 \
        tryApplyingRuntimeArgsToSrc<i + 1> (rtArgs, srcName);                                      \
    }

/** A helper macro to avoid repetitive boilerplate code when implementing a binary expression template class
    that defines an expression between two vector-like sources.

    It expects that the expression class has a suitable value_type defined before this, that the second
    class template type name is SrcAType and the third class template type name is SrcBType.

    It defines the member srcAName of type SrcAType, srcBName of type SrcB and storageInfo of type
    CombinedStorageInfo<SrcAStorageInfoType, SrcBStorageInfoType>, an Expression type, a constructor,
    a getStorageInfo(), a size() and an isNotAliased (const void*)
    member function according to the expression template conventions.

    Note that this macro contains a private and public sections and ends with the public access specifier.
    Therefore all code following this macro will be in the public section if not explicitly specified
    differently.
 */
#define VCTR_COMMON_BINARY_VEC_VEC_EXPRESSION_MEMBERS(ExpressionName, srcAName, srcBName)                                              \
private:                                                                                                                               \
    using Expression = ExpressionTypes<value_type, SrcAType, SrcBType>;                                                                \
    using SrcAStorageInfoType = std::invoke_result_t<decltype (&std::remove_cvref_t<SrcAType>::getStorageInfo), SrcAType>;             \
    using SrcBStorageInfoType = std::invoke_result_t<decltype (&std::remove_cvref_t<SrcBType>::getStorageInfo), SrcBType>;             \
                                                                                                                                       \
    SrcAType srcAName;                                                                                                                 \
    SrcBType srcBName;                                                                                                                 \
    const ::vctr::CombinedStorageInfo<std::remove_cvref_t<SrcAStorageInfoType>, std::remove_cvref_t<SrcBStorageInfoType>> storageInfo; \
                                                                                                                                       \
public:                                                                                                                                \
    template <class SrcA, class SrcB>                                                                                                  \
    constexpr ExpressionName (SrcA&& a, SrcB&& b)                                                                                      \
      : srcAName (std::forward<SrcA> (a)),                                                                                             \
        srcBName (std::forward<SrcB> (b)),                                                                                             \
        storageInfo (srcAName.getStorageInfo(), srcBName.getStorageInfo())                                                             \
    {}                                                                                                                                 \
                                                                                                                                       \
    constexpr const auto& getStorageInfo() const { return storageInfo; }                                                               \
                                                                                                                                       \
    constexpr size_t size() const { return srcAName.size(); }                                                                          \
                                                                                                                                       \
    constexpr bool isNotAliased (const void* dst) const                                                                                \
    {                                                                                                                                  \
        if constexpr (is::expression<SrcAType> && is::anyVctr<SrcBType>)                                                               \
        {                                                                                                                              \
            return dst != srcBName.data();                                                                                             \
        }                                                                                                                              \
                                                                                                                                       \
        if constexpr (is::anyVctr<SrcAType> && is::expression<SrcBType>)                                                               \
        {                                                                                                                              \
            return dst != srcAName.data();                                                                                             \
        }                                                                                                                              \
                                                                                                                                       \
        return true;                                                                                                                   \
    }

/** A helper macro to avoid repetitive boilerplate code when implementing a binary expression template class
    that defines an expression between a single value and a vector

    It expects that the expression class has a suitable value_type defined before this and that the second
    class template type name is SrcType.

    It defines the member srcName of type SrcType, singleName of type Expression::CommonSrcElement::Type
    an Expression type, a constructor, a getStorageInfo(), a size() and an isNotAliased (const void*)
    member function according to the expression template conventions.

    Note that this macro contains a private and public sections and ends with the public access specifier.
    Therefore all code following this macro will be in the public section if not explicitly specified
    differently.
 */
#define VCTR_COMMON_BINARY_SINGLE_VEC_EXPRESSION_MEMBERS(ExpressionName, srcVecName, srcSingleName)   \
private:                                                                                              \
    using Expression = ExpressionTypes<value_type, SrcType>;                                          \
                                                                                                      \
    SrcType srcVecName;                                                                               \
    typename Expression::CommonSrcElement::Type srcSingleName;                                        \
public:                                                                                               \
                                                                                                      \
    template <class Src>                                                                              \
    constexpr ExpressionName (typename Expression::CommonSrcElement::Type a, Src&& b)                 \
        : srcVecName (std::forward<Src> (b)),                                                         \
          srcSingleName (a)                                                                           \
    {}                                                                                                \
                                                                                                      \
    constexpr const auto& getStorageInfo() const { return srcVecName.getStorageInfo(); }              \
                                                                                                      \
    constexpr size_t size() const { return srcVecName.size(); }                                       \
    constexpr bool isNotAliased (const void* other) const { return srcVecName.isNotAliased (other); }

/** Forwards prepareNeonEvaluation(), prepareAVXEvaluation() and prepareSSEEvaluation() if the SrcType supplies them. */
#define VCTR_FORWARD_PREPARE_SIMD_EVALUATION_UNARY_EXPRESSION_MEMBER_FUNCTIONS                    \
    void prepareNeonEvaluation() const                                                            \
    requires ::vctr::has::prepareNeonEvaluation<SrcType>                                          \
    {                                                                                             \
        src.prepareNeonEvaluation();                                                              \
    }                                                                                             \
                                                                                                  \
    VCTR_FORCEDINLINE  VCTR_TARGET ("avx") void prepareAVXEvaluation() const                      \
    requires ::vctr::has::prepareAVXEvaluation<SrcType> && Expression::CommonElement::isRealFloat \
    {                                                                                             \
        src.prepareAVXEvaluation();                                                               \
    }                                                                                             \
                                                                                                  \
    VCTR_FORCEDINLINE  VCTR_TARGET ("avx2") void prepareAVXEvaluation() const                     \
    requires ::vctr::has::prepareAVXEvaluation<SrcType> && Expression::CommonElement::isInt       \
    {                                                                                             \
        src.prepareAVXEvaluation();                                                               \
    }                                                                                             \
                                                                                                  \
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const                    \
    requires ::vctr::has::prepareSSEEvaluation<SrcType>                                           \
    {                                                                                             \
        src.prepareSSEEvaluation();                                                               \
    }

/** Forwards prepareNeonEvaluation(), prepareAVXEvaluation() and prepareSSEEvaluation() if both source types supply them. */
#define VCTR_FORWARD_PREPARE_SIMD_EVALUATION_BINARY_EXPRESSION_MEMBER_FUNCTIONS(srcAName, srcBName)                                               \
    void prepareNeonEvaluation() const                                                                                                            \
    requires ::vctr::has::prepareNeonEvaluation<SrcAType> && ::vctr::has::prepareNeonEvaluation<SrcBType>                                         \
    {                                                                                                                                             \
        srcAName.prepareNeonEvaluation();                                                                                                         \
        srcBName.prepareNeonEvaluation();                                                                                                         \
    }                                                                                                                                             \
                                                                                                                                                  \
    VCTR_FORCEDINLINE  VCTR_TARGET ("avx") void prepareAVXEvaluation() const                                                                      \
    requires ::vctr::has::prepareAVXEvaluation<SrcAType> && ::vctr::has::prepareAVXEvaluation<SrcBType> && Expression::CommonElement::isRealFloat \
    {                                                                                                                                             \
        srcAName.prepareAVXEvaluation();                                                                                                          \
        srcBName.prepareAVXEvaluation();                                                                                                          \
    }                                                                                                                                             \
                                                                                                                                                  \
    VCTR_FORCEDINLINE  VCTR_TARGET ("avx2") void prepareAVXEvaluation() const                                                                     \
    requires ::vctr::has::prepareAVXEvaluation<SrcAType> && ::vctr::has::prepareAVXEvaluation<SrcBType> && Expression::CommonElement::isInt       \
    {                                                                                                                                             \
        srcAName.prepareAVXEvaluation();                                                                                                          \
        srcBName.prepareAVXEvaluation();                                                                                                          \
    }                                                                                                                                             \
                                                                                                                                                  \
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void prepareSSEEvaluation() const                                                                    \
    requires ::vctr::has::prepareSSEEvaluation<SrcAType> && ::vctr::has::prepareSSEEvaluation<SrcBType>                                           \
    {                                                                                                                                             \
        srcAName.prepareSSEEvaluation();                                                                                                          \
        srcBName.prepareSSEEvaluation();                                                                                                          \
    }
// clang-format on