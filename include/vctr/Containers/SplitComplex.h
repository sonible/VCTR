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

#include <complex>

namespace vctr
{
namespace detail
{
/** Maps a container type to the real valued container type a SplitComplexBase uses to store the real and imaginary
    parts. Used by the SplitComplexBase deduction guide.

    Containers holding std::complex values are mapped to the equivalent container holding the underlying real
    type, all other types are passed through unchanged.
 */
template <class T>
struct SplitComplexContainerType
{
    using Type = T;
};

/** Maps Vector<std::complex<T>> to Vector<T>, keeping the allocator. */
template <class T, template <class> class A>
struct SplitComplexContainerType<Vector<std::complex<T>, A>>
{
    using Type = Vector<T, A>;
};

/** Maps Array<std::complex<T>, e> to Array<T, e>.

    The storage extent of an Array depends on its element type, so it must not be taken over from the complex array.
 */
template <class T, size_t e, size_t s>
struct SplitComplexContainerType<Array<std::complex<T>, e, s>>
{
    using Type = Array<T, e>;
};
} // namespace detail


/** A container for complex values that stores the real and imaginary parts in two separate, equally sized buffers
    instead of interleaved like std::complex does.

    This layout allows element-wise complex math to be evaluated without any dependencies between neighbouring
    elements, which is ideal for SIMD vectorisation. The math operations are available as allocation free free
    functions and operators in Expressions/SplitComplex.

    The ContainerTypeParam decides about ownership and size: Use SplitComplexVector for an owning, resizable container,
    SplitComplexArray for an owning container with a compile time size and SplitComplexSpan for a non-owning view.
    Use SplitComplexSpan<const T> for a read-only view.

    Interleaved std::complex containers convert to split-complex containers through the constructor and assignment
    operator. To convert a split-complex container or expression back into interleaved values, use
    vctr::realImagToComplex.

    @tparam ContainerTypeParam   Any VCTR container holding a real floating point value_type, e.g. Vector<float>,
                                 Array<float, n>, Span<float> or Span<float, n>. A const qualifier on the container type is ignored, use a
                                 const value type to make the elements read-only.

    @ingroup Core
 */
template <is::anyVctrWithRealFloatValueType ContainerTypeParam>
class SplitComplexBase
{
public:
    //==============================================================================
    /** The type of the containers storing the real and imaginary parts. This is ContainerTypeParam without a const
        qualifier, so the members stay assignable and movable even if a const container type is passed.
     */
    using ContainerType = std::remove_const_t<ContainerTypeParam>;

    /** The real floating point type of the real and imaginary parts, e.g. float or double. */
    using value_type = std::remove_const_t<typename ContainerType::value_type>;

    /** The std::complex type matching value_type, returned by the element access functions. */
    using ComplexType = std::complex<value_type>;

    /** The element type of the underlying containers, which is const qualified for a SplitComplexSpan<const T>.

        Note that ContainerType::value_type can't be used for this, as VctrBase strips the const qualifier from it.
     */
    using element_type = std::remove_reference_t<decltype (*std::declval<ContainerType&>().data())>;

    /** True if the elements can be modified through this container, false for a SplitComplexSpan<const T>. */
    static constexpr bool isMutable = ! std::is_const_v<element_type>;

    //==============================================================================
    // Constructors
    //==============================================================================

    /** Creates a default constructed SplitComplexBase. Only available for owning containers.

        For a SplitComplexVector this creates an empty container, for a SplitComplexArray the elements
        are uninitialised, just like for a default constructed vctr::Array.
     */
    constexpr SplitComplexBase() requires std::default_initializable<ContainerType> = default;

    /** Creates a SplitComplexBase with the given size and all values initialised to zero. Only available for a SplitComplexVector. */
    explicit SplitComplexBase (size_t size)
    requires is::vctrVector<ContainerType>
        : realParts (size, value_type (0)),
          imagParts (size, value_type (0))
    { }

    /** Creates a SplitComplexBase from a real and an imaginary part container of the same size.

        Owning containers copy the data, views refer to the passed containers.
     */
    template <class Real, class Imag>
    requires std::constructible_from<ContainerType, Real&&> && std::constructible_from<ContainerType, Imag&&>
    constexpr SplitComplexBase (Real&& realPart, Imag&& imagPart)
        : realParts (std::forward<Real> (realPart)),
          imagParts (std::forward<Imag> (imagPart))
    {
        VCTR_ASSERT (realParts.size() == imagParts.size());
    }

    /** Creates a SplitComplexBase by converting from another one, e.g. a SplitComplexSpan viewing a SplitComplexVector,
        or a SplitComplexVector holding a copy of a SplitComplexSpan.
     */
    template <class Other>
    requires (! std::same_as<Other, ContainerTypeParam>) && std::constructible_from<ContainerType, Span<value_type>>
    constexpr SplitComplexBase (SplitComplexBase<Other>& other)
        : realParts (other.real()),
          imagParts (other.imag())
    { }

    /** @copydoc SplitComplexBase(SplitComplexBase<Other>&) */
    template <class Other>
    requires (! std::same_as<Other, ContainerTypeParam>) && std::constructible_from<ContainerType, Span<const value_type>>
    constexpr SplitComplexBase (const SplitComplexBase<Other>& other)
        : realParts (other.real()),
          imagParts (other.imag())
    { }

    /** Creates a SplitComplexBase by deinterleaving a container of std::complex values. Only available for owning containers.

        Allows implicit conversion from an interleaved container.
        For containers with a compile time size, the size of the interleaved container has to match.
     */
    template <is::anyVctrWithComplexFloatValueType Interleaved>
    requires (! is::view<ContainerType>)
    SplitComplexBase (const Interleaved& interleaved)
    {
        if constexpr (is::vctrVector<ContainerType>)
            resize (interleaved.size());

        *this = interleaved;
    }

    /** Creates a split-complex container from a split-complex expression. Only available for owning containers.

        Allows implicit conversion from an expression. For containers with a compile time size, the size of the
        expression has to match.
     */
    template <is::splitComplexExpression Expression>
    requires (! is::view<ContainerType>)
    constexpr SplitComplexBase (const Expression& expression)
    {
        *this = expression;
    }

    //==============================================================================
    // Assignment
    //==============================================================================
    // Declaring the copy assignment operators below suppresses the implicit copy and move constructors, so they are
    // explicitly defaulted here.

    /** Copy constructor. Owning containers copy the data, views refer to the same data as the other view. */
    constexpr SplitComplexBase (const SplitComplexBase&) = default;

    /** Move constructor. A SplitComplexVector takes over the buffers of the other container. */
    constexpr SplitComplexBase (SplitComplexBase&&) = default;

    /** Copy and move assignment of owning containers, e.g. a SplitComplexVector or SplitComplexArray. */
    constexpr SplitComplexBase& operator= (const SplitComplexBase&)
    requires (! is::view<ContainerType>) = default;

    /** @copydoc operator=(const SplitComplexBase&) */
    constexpr SplitComplexBase& operator= (SplitComplexBase&&)
    requires (! is::view<ContainerType>) = default;

    /** Copies the elements viewed by another span of the same type into the elements viewed by this span.

        Like vctr::Span, a SplitComplexSpan never rebinds on assignment. This makes assigning a span of the same type
        behave like assigning any other split complex container. Both spans need to have the same size.
        A read-only SplitComplexSpan<const T> can't be assigned to.
     */
    constexpr SplitComplexBase& operator= (const SplitComplexBase& other)
    requires is::view<ContainerType> && isMutable
    {
        VCTR_ASSERT (size() == other.size());

        realParts = other.real();
        imagParts = other.imag();
        return *this;
    }

    /** @copydoc operator=(const SplitComplexBase&) */
    constexpr SplitComplexBase& operator= (SplitComplexBase&& other)
    requires is::view<ContainerType> && isMutable
    {
        return *this = std::as_const (other);
    }

    /** Assigns the result of a split-complex expression to this container.

        A SplitComplexVector is resized if its size differs from the expression size, other containers need to have
        the same size. The expression may read this container, e.g. x = x * y.
     */
    template <is::splitComplexExpression Expression>
    requires isMutable
    constexpr void operator= (const Expression& expression)
    {
        if constexpr (is::vctrVector<ContainerType>)
            resize (expression.size());

        VCTR_ASSERT (expression.size() == size());
        assignSplitComplexExpression (expression);
    }

    /** Copies the elements of another SplitComplexBase of identical size. */
    template <class Other>
    requires isMutable && (std::convertible_to<typename SplitComplexBase<Other>::value_type, value_type>)
    constexpr void operator= (const SplitComplexBase<Other>& other)
    {
        VCTR_ASSERT (size() == other.size());

        realParts = other.real();
        imagParts = other.imag();
    }

    /** Deinterleaves a container of std::complex values of identical size into this container. */
    template <is::anyVctrWithComplexFloatValueType Interleaved>
    requires isMutable
    constexpr void operator= (const Interleaved& interleaved)
    {
        VCTR_ASSERT (size() == interleaved.size());

        const auto* src = interleaved.data();
        const auto n = size();

        for (size_t i = 0; i < n; ++i)
        {
            realParts[i] = src[i].real();
            imagParts[i] = src[i].imag();
        }
    }

    //==============================================================================
    // Element access
    //==============================================================================

    /** Returns a view of the real parts.

        The constness of the elements is deduced from the underlying container: It is read-only for a const owning
        container or a SplitComplexSpan<const T>. Like vctr::Span, a const SplitComplexSpan<T> still returns a mutable view.
     */
    constexpr auto real() const { return Span (realParts); }

    /** Returns a view of the imaginary parts. See real() const for the constness of the returned view. */
    constexpr auto imag() const { return Span (imagParts); }

    /** Returns a view of the real parts. It is mutable unless this is a SplitComplexSpan<const T>. */
    constexpr auto real() { return Span (realParts); }

    /** Returns a view of the imaginary parts. It is mutable unless this is a SplitComplexSpan<const T>. */
    constexpr auto imag() { return Span (imagParts); }

    /** Returns a copy of the complex value at index i. Use set to modify it.
     */
    constexpr ComplexType get (size_t i) const { return { realParts[i], imagParts[i] }; }

    /** Sets the real and imaginary part at index i. */
    constexpr void set (size_t i, value_type realValue, value_type imagValue)
    requires isMutable
    {
        realParts[i] = realValue;
        imagParts[i] = imagValue;
    }

    /** Sets the complex value at index i. */
    constexpr void set (size_t i, ComplexType value)
    requires isMutable
    {
        set (i, value.real(), value.imag());
    }

    //==============================================================================
    // Accessing sub spans
    //==============================================================================
    // These forward to the subSpan functions of the underlying containers, so they work for every container type and
    // the returned SplitComplexSpan has the same extent and constness as a subSpan of the underlying container: It is
    // read-only for a const owning container or a SplitComplexSpan<const T>, see real() const.

    /** Returns a SplitComplexSpan that views the elements from startIdx to the end.

        This overload with a compile time start index returns a SplitComplexSpan with a static extent in case this
        container also has a static extent.
     */
    template <size_t startIdx>
    constexpr auto subSpan()
    {
        return makeSplitComplexSpan (realParts.template subSpan<startIdx>(), imagParts.template subSpan<startIdx>());
    }

    /** Returns a SplitComplexSpan that views the elements from startIdx to the end.

        This overload with a compile time start index returns a SplitComplexSpan with a static extent in case this
        container also has a static extent.
     */
    template <size_t startIdx>
    constexpr auto subSpan() const
    {
        return makeSplitComplexSpan (realParts.template subSpan<startIdx>(), imagParts.template subSpan<startIdx>());
    }

    /** Returns a SplitComplexSpan that views the elements from startIdx to the end.

        This overload with a runtime start index always returns a SplitComplexSpan with a dynamic extent.
     */
    constexpr auto subSpan (size_t startIdx)
    {
        return makeSplitComplexSpan (realParts.subSpan (startIdx), imagParts.subSpan (startIdx));
    }

    /** Returns a SplitComplexSpan that views the elements from startIdx to the end.

        This overload with a runtime start index always returns a SplitComplexSpan with a dynamic extent.
     */
    constexpr auto subSpan (size_t startIdx) const
    {
        return makeSplitComplexSpan (realParts.subSpan (startIdx), imagParts.subSpan (startIdx));
    }

    /** Returns a SplitComplexSpan that views numElements elements, starting at startIdx.

        This overload with a compile time length always returns a SplitComplexSpan with a static extent.
     */
    template <size_t startIdx, size_t numElements>
    constexpr auto subSpan()
    {
        return makeSplitComplexSpan (realParts.template subSpan<startIdx, numElements>(), imagParts.template subSpan<startIdx, numElements>());
    }

    /** Returns a SplitComplexSpan that views numElements elements, starting at startIdx.

        This overload with a compile time length always returns a SplitComplexSpan with a static extent.
     */
    template <size_t startIdx, size_t numElements>
    constexpr auto subSpan() const
    {
        return makeSplitComplexSpan (realParts.template subSpan<startIdx, numElements>(), imagParts.template subSpan<startIdx, numElements>());
    }

    /** Returns a SplitComplexSpan that views numElements elements, starting at startIdx.

        This overload with a runtime length always returns a SplitComplexSpan with a dynamic extent.
     */
    constexpr auto subSpan (size_t startIdx, size_t numElements)
    {
        return makeSplitComplexSpan (realParts.subSpan (startIdx, numElements), imagParts.subSpan (startIdx, numElements));
    }

    /** Returns a SplitComplexSpan that views numElements elements, starting at startIdx.

        This overload with a runtime length always returns a SplitComplexSpan with a dynamic extent.
     */
    constexpr auto subSpan (size_t startIdx, size_t numElements) const
    {
        return makeSplitComplexSpan (realParts.subSpan (startIdx, numElements), imagParts.subSpan (startIdx, numElements));
    }

    //==============================================================================
    // Size and content manipulation
    //==============================================================================

    /** Returns the number of complex values. */
    constexpr size_t size() const { return realParts.size(); }

    /** Returns true if the container holds no values. */
    constexpr bool empty() const { return realParts.empty(); }

    /** Resizes both parts. Only available for a SplitComplexVector. New elements are zero. */
    constexpr void resize (size_t newSize)
    requires is::vctrVector<ContainerType>
    {
        realParts.resize (newSize);
        imagParts.resize (newSize);
    }

    /** Sets all elements to the given complex value. */
    constexpr void fill (ComplexType value)
    requires isMutable
    {
        realParts.fill (value.real());
        imagParts.fill (value.imag());
    }

    /** Removes all elements, like std::vector::clear. Only available for a SplitComplexVector.

        To set all elements to zero while keeping the size, use fill ({}).
     */
    constexpr void clear()
    requires is::vctrVector<ContainerType>
    {
        realParts.clear();
        imagParts.clear();
    }

    //==============================================================================
    // Math operators.
    //==============================================================================
    // The compound assignment operators build the split-complex expressions defined in Expressions/SplitComplex and
    // assign them to this container. Every element is completely evaluated before it is stored, so it is safe that this
    // container is also a source of the expression.

    /** Multiplies this by a split-complex vector or expression in place. */
    template <is::anySplitComplexVectorOrExpression V>
    constexpr void operator*= (const V& v)
    requires isMutable
    {
        const auto& self = *this;
        *this = self * v;
    }

    /** Multiplies this by a real constant in place. */
    constexpr void operator*= (value_type c)
    requires isMutable
    {
        const auto& self = *this;
        *this = self * c;
    }

    /** Multiplies this by a complex constant in place. */
    constexpr void operator*= (ComplexType c)
    requires isMutable
    {
        const auto& self = *this;
        *this = self * c;
    }

    /** Divides this by a split-complex vector or expression in place. */
    template <is::anySplitComplexVectorOrExpression V>
    constexpr void operator/= (const V& v)
    requires isMutable
    {
        const auto& self = *this;
        *this = self / v;
    }

    /** Divides this by a real constant in place. */
    constexpr void operator/= (value_type c)
    requires isMutable
    {
        const auto& self = *this;
        *this = self / c;
    }

    /** Divides this by a complex constant in place. */
    constexpr void operator/= (ComplexType c)
    requires isMutable
    {
        const auto& self = *this;
        *this = self / c;
    }

    /** Adds a split-complex vector or expression to this in place. */
    template <is::anySplitComplexVectorOrExpression V>
    constexpr void operator+= (const V& v)
    requires isMutable
    {
        const auto& self = *this;
        *this = self + v;
    }

    /** Adds the product of two split-complex sources to this in place.

        This is evaluated as a fused multiply-accumulate operation, see vctr::multiplyAccumulate.
     */
    template <size_t e, class SrcAType, class SrcBType>
    constexpr void operator+= (const expressions::SplitComplexMultiply<e, SrcAType, SrcBType>& product)
    requires isMutable
    {
        const auto& self = *this;
        *this = product.addedTo (self);
    }

    /** Overload for a temporary product, which moves its sources into the fused expression instead of copying them. */
    template <size_t e, class SrcAType, class SrcBType>
    constexpr void operator+= (expressions::SplitComplexMultiply<e, SrcAType, SrcBType>&& product)
    requires isMutable
    {
        const auto& self = *this;
        *this = std::move (product).addedTo (self);
    }

    /** Adds a real constant to the real parts in place. */
    constexpr void operator+= (value_type c)
    requires isMutable
    {
        const auto& self = *this;
        *this = self + ComplexType (c);
    }

    /** Adds a complex constant to this in place. */
    constexpr void operator+= (ComplexType c)
    requires isMutable
    {
        const auto& self = *this;
        *this = self + c;
    }

    /** Subtracts a split-complex vector or expression from this in place. */
    template <is::anySplitComplexVectorOrExpression V>
    constexpr void operator-= (const V& v)
    requires isMutable
    {
        const auto& self = *this;
        *this = self - v;
    }

    /** Subtracts the product of two split-complex sources from this in place.

        This is evaluated as a fused multiply-subtract operation, see vctr::multiplySubtract.
     */
    template <size_t e, class SrcAType, class SrcBType>
    constexpr void operator-= (const expressions::SplitComplexMultiply<e, SrcAType, SrcBType>& product)
    requires isMutable
    {
        const auto& self = *this;
        *this = product.subtractedFrom (self);
    }

    /** Overload for a temporary product, which moves its sources into the fused expression instead of copying them. */
    template <size_t e, class SrcAType, class SrcBType>
    constexpr void operator-= (expressions::SplitComplexMultiply<e, SrcAType, SrcBType>&& product)
    requires isMutable
    {
        const auto& self = *this;
        *this = std::move (product).subtractedFrom (self);
    }

    /** Subtracts a real constant from the real parts in place. */
    constexpr void operator-= (value_type c)
    requires isMutable
    {
        const auto& self = *this;
        *this = self - ComplexType (c);
    }

    /** Subtracts a complex constant from this in place. */
    constexpr void operator-= (ComplexType c)
    requires isMutable
    {
        const auto& self = *this;
        *this = self - c;
    }

private:
    //==============================================================================
    /** Creates a SplitComplexSpan from the real and imaginary part spans returned by the subSpan functions of the
        underlying containers. Both spans always have the same type.
     */
    template <class SpanType>
    static constexpr auto makeSplitComplexSpan (SpanType realSpan, SpanType imagSpan)
    {
        return SplitComplexBase<SpanType> (realSpan, imagSpan);
    }

    /** Evaluates the split-complex expression and writes the results to realParts and imagParts.

        The expression is copied into a local variable first. Since split-complex expressions hold all their sources by
        value, this allows the compiler to keep the data pointers of the sources in registers, instead of reloading them
        in every iteration because a store might have modified the expression.

        The destination may also be one of the sources, e.g. x = x * y. Every element (or SIMD block of elements) is
        completely evaluated before its real and imaginary results are stored, which is safe because all split-complex
        expressions are element-wise.

        Like VctrBase::assignExpressionTemplate, this picks the best available SIMD instruction set at runtime and
        handles the remaining elements that don't fill a full SIMD register in a scalar loop.
     */
    template <class Expression>
    constexpr void assignSplitComplexExpression (const Expression& expression)
    {
        if (! std::is_constant_evaluated())
        {
            if constexpr (has::getNeon<Expression>)
            {
                assignSplitComplexExpressionNeon (expression);
                return;
            }

            if constexpr (has::getAVX<Expression>)
            {
                if (Config::supportedCPUInstructionSets.fma)
                {
                    assignSplitComplexExpressionFMA (expression);
                    return;
                }
            }

            if constexpr (has::getSSE<Expression>)
            {
                if (Config::supportedCPUInstructionSets.sse4_1)
                {
                    assignSplitComplexExpressionSSE4_1 (expression);
                    return;
                }
            }
        }

        assignSplitComplexExpressionScalar (expression, 0);
    }

    /** The type used to hold the expression while evaluating it.

        Expressions that only hold views of their sources are copied into a local variable, which allows the compiler to
        keep the source pointers in registers. Through a reference, it would have to reload them after every store.
        Expressions that own containers, e.g. an rvalue Vector passed to makeSplitComplexExpression, are not trivially
        copyable. Copying them would allocate and copy their storage, so they are evaluated through a reference.
     */
    template <class Expression>
    using LocalExpression = std::conditional_t<std::is_trivially_copyable_v<Expression>, const Expression, const Expression&>;

    /** Evaluates the elements from startIdx to the end one at a time. Also used for the tail of the SIMD loops. */
    template <class Expression>
    constexpr void assignSplitComplexExpressionScalar (const Expression& expression, size_t startIdx)
    {
        LocalExpression<Expression> e = expression;
        auto* r = realParts.data();
        auto* i = imagParts.data();
        const auto n = size();

        for (auto idx = startIdx; idx < n; ++idx)
        {
            const auto value = e[idx];
            r[idx] = value.real();
            i[idx] = value.imag();
        }
    }

    /** The Neon version of assignSplitComplexExpression. Evaluates full Neon registers, then the remaining elements one at a time. */
    template <class Expression>
    void assignSplitComplexExpressionNeon (const Expression& expression)
    requires Config::archARM
    {
        constexpr auto inc = NeonRegister<value_type>::numElements;
        const auto nSIMD = detail::previousMultipleOf<inc> (size());

        LocalExpression<Expression> e = expression;
        e.prepareNeonEvaluation();
        auto* r = realParts.data();
        auto* i = imagParts.data();

        size_t idx = 0;
        for (; idx < nSIMD; idx += inc)
        {
            const auto values = e.getNeon (idx);
            values.re.store (r + idx);
            values.im.store (i + idx);
        }

        assignSplitComplexExpressionScalar (e, idx);
    }

    /** The AVX version of assignSplitComplexExpression, compiled with FMA support. Evaluates full AVX registers, then the
        remaining elements one at a time.
     */
    template <class Expression>
    VCTR_TARGET ("fma")
    void assignSplitComplexExpressionFMA (const Expression& expression)
    requires Config::archX64
    {
        constexpr auto inc = AVXRegister<value_type>::numElements;
        const auto nSIMD = detail::previousMultipleOf<inc> (size());

        LocalExpression<Expression> e = expression;
        e.prepareAVXEvaluation();
        auto* r = realParts.data();
        auto* i = imagParts.data();

        size_t idx = 0;
        for (; idx < nSIMD; idx += inc)
        {
            const auto values = e.getAVX (idx);
            values.re.storeUnaligned (r + idx);
            values.im.storeUnaligned (i + idx);
        }

        assignSplitComplexExpressionScalar (e, idx);
    }

    /** The SSE 4.1 version of assignSplitComplexExpression. Evaluates full SSE registers, then the remaining elements
        one at a time.
     */
    template <class Expression>
    VCTR_TARGET ("sse4.1")
    void assignSplitComplexExpressionSSE4_1 (const Expression& expression)
    requires Config::archX64
    {
        constexpr auto inc = SSERegister<value_type>::numElements;
        const auto nSIMD = detail::previousMultipleOf<inc> (size());

        LocalExpression<Expression> e = expression;
        e.prepareSSEEvaluation();
        auto* r = realParts.data();
        auto* i = imagParts.data();

        size_t idx = 0;
        for (; idx < nSIMD; idx += inc)
        {
            const auto values = e.getSSE (idx);
            values.re.storeUnaligned (r + idx);
            values.im.storeUnaligned (i + idx);
        }

        assignSplitComplexExpressionScalar (e, idx);
    }

    //==============================================================================
    /** The container holding (or viewing) the real parts. */
    ContainerType realParts;

    /** The container holding (or viewing) the imaginary parts. It always has the same size as realParts. */
    ContainerType imagParts;
};

/** Deduces the real storage type from an interleaved complex container. */
template <class Interleaved>
SplitComplexBase (const Interleaved&) -> SplitComplexBase<typename detail::SplitComplexContainerType<Interleaved>::Type>;

/** Deduces a SplitComplexVector when constructing from a split-complex expression, like a Vector constructed from an
    expression.
 */
template <is::splitComplexExpression Expression>
SplitComplexBase (const Expression&) -> SplitComplexBase<Vector<typename Expression::value_type>>;

/** Compares lhs and rhs for equality.

    They are considered equal if their size is the same and every complex value at a certain index in lhs compares
    equal to the corresponding value at the same index in rhs. The container types may differ, e.g. a
    SplitComplexVector can be compared to a SplitComplexSpan.
 */
template <class LhsContainerType, class RhsContainerType>
requires std::same_as<typename SplitComplexBase<LhsContainerType>::value_type, typename SplitComplexBase<RhsContainerType>::value_type>
constexpr bool operator== (const SplitComplexBase<LhsContainerType>& lhs, const SplitComplexBase<RhsContainerType>& rhs)
{
    return lhs.real() == rhs.real() && lhs.imag() == rhs.imag();
}

//==============================================================================
/** An owning split complex container. */
template <is::realFloatNumber T>
using SplitComplexVector = SplitComplexBase<Vector<T>>;

/** An owning split complex container with a compile time extent. */
template <is::realFloatNumber T, size_t extent>
using SplitComplexArray = SplitComplexBase<Array<T, extent>>;

/** A non-owning view to split complex data. Use a const T for a read-only view. */
template <is::realFloatNumber T, size_t extent = std::dynamic_extent>
using SplitComplexSpan = SplitComplexBase<Span<T, extent>>;
} // namespace vctr
