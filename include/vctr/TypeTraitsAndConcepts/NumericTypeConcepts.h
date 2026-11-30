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
template <class T>
constexpr bool isNumber = std::is_arithmetic_v<T>;

template <std::floating_point T>
constexpr bool isNumber<std::complex<T>> = true;

template <class T>
constexpr bool isComplex = false;

template <std::floating_point T>
constexpr bool isComplex<std::complex<T>> = true;

template <class>
constexpr bool isStdRatio = false;

template <intmax_t n, intmax_t d>
constexpr bool isStdRatio<std::ratio<n, d>> = true;
} // namespace vctr::detail

namespace vctr::is
{

/** Constrains a type to represent a real valued or std::complex number type */
template <class T>
concept number = detail::isNumber<T>;

/** Constrains a type to represent a real valued integer number */
template <class T>
concept intNumber = std::is_integral_v<std::remove_cvref_t<T>>;

/** Constrains a type to represent a real valued 32 bit integer number */
template <class T>
concept int32Number = intNumber<T> && sizeof (T) == 4;

/** Constrains a type to represent a real valued 64 bit integer number */
template <class T>
concept int64Number = intNumber<T> && sizeof (T) == 8;

/** Constrains a type to represent a real valued signed number (e.g. realFloatNumber or signedIntNumber) */
template <class T>
concept signedNumber = std::is_signed_v<std::remove_cvref_t<T>>;

/** Constrains a type to represent a real valued signed integer number */
template <class T>
concept signedIntNumber = intNumber<T> && signedNumber<T>;

/** Constrains a type to represent a real valued unsigned integer number */
// clang-format off
template <class T>
concept unsignedIntNumber = intNumber<T> && ! signedNumber<T>;
// clang-format on

/** Constrains a type to represent a real valued number */
template <class T>
concept realNumber = std::is_arithmetic_v<T>;

/** Constrains a type to represent a real valued floating point number */
template <class T>
concept realFloatNumber = std::is_floating_point_v<std::remove_cvref_t<T>>;

/** Constrains a type to represent a complex valued floating point number (e.g. std::complex<float> or std::complex<double>) */
template <class T>
concept complexFloatNumber = detail::isComplex<std::remove_cvref_t<T>>;

/** Constrains a type to represent a real or complex valued floating point number */
template <class T>
concept realOrComplexFloatNumber = realFloatNumber<T> || complexFloatNumber<T>;

/** Constrains a type to be one of the element types the SIMD register wrappers are specialised for.

    These are float, double and the 32 and 64 bit signed and unsigned integers, for AVXRegister, SSERegister and
    NeonRegister alike. Other arithmetic types, e.g. 8 or 16 bit integers or long double, have no SIMD implementation.
 */
template <class T>
concept simdRegisterNumber = std::same_as<std::remove_cvref_t<T>, float> || std::same_as<std::remove_cvref_t<T>, double>
                             || std::same_as<std::remove_cvref_t<T>, int32_t> || std::same_as<std::remove_cvref_t<T>, uint32_t>
                             || std::same_as<std::remove_cvref_t<T>, int64_t> || std::same_as<std::remove_cvref_t<T>, uint64_t>;

/** Constrains a type to be any std::ratio. */
template <class T>
concept stdRatio = detail::isStdRatio<T>;

/** Constrains a type to be of the type DisabledConstant */
template <class T>
concept disabledConstant = std::same_as<DisabledConstant, T>;

} // namespace vctr::is
