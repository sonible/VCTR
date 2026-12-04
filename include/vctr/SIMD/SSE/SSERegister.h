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

template <class T>
struct SSERegister
{
    static constexpr SSERegister broadcast (const T&) { return {}; }
};

#if VCTR_X64

template <>
struct SSERegister<float>
{
    static constexpr size_t numElements = 4;

    using NativeType = __m128;
    __m128 value;

    //==============================================================================
    // Loading
    // clang-format off
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadUnaligned (const float* d)  { return { _mm_loadu_ps (d) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadAligned   (const float* d)  { return { _mm_load_ps (d) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister broadcast     (float x)         { return { _mm_load1_ps (&x) }; }

    //==============================================================================
    // Storing
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeUnaligned (float* d) const { _mm_storeu_ps (d, value); }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeAligned   (float* d) const { _mm_store_ps (d, value); }

    //==============================================================================
    // Generate Compare Masks
    // clang-format on
    template <CompareOp op>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister compare (SSERegister a, SSERegister b)
    {
        // The predicate based _mm_cmp_ps requires AVX, so we dispatch to the dedicated SSE compare functions
        if constexpr (op == CompareOp::less)
            return { _mm_cmplt_ps (a.value, b.value) };
        else if constexpr (op == CompareOp::lessOrEqual)
            return { _mm_cmple_ps (a.value, b.value) };
        else if constexpr (op == CompareOp::greater)
            return { _mm_cmpgt_ps (a.value, b.value) };
        else if constexpr (op == CompareOp::greaterOrEqual)
            return { _mm_cmpge_ps (a.value, b.value) };
        else if constexpr (op == CompareOp::equal)
            return { _mm_cmpeq_ps (a.value, b.value) };
        else
            return { _mm_cmpneq_ps (a.value, b.value) };
    }
    // clang-format off

    //==============================================================================
    // Bit Operations
    /** Evaluates a & (! b) - so b is negated. */
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseAndNot (SSERegister a, SSERegister b) { return { _mm_andnot_ps (b.value, a.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseAnd    (SSERegister a, SSERegister b) { return { _mm_and_ps (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseBlend  (SSERegister a, SSERegister b, SSERegister mask) { return { _mm_blendv_ps (a.value, b.value, mask.value) }; }

    //==============================================================================
    // Math
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister floor (SSERegister x)              { return { _mm_floor_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister ceil (SSERegister x)               { return { _mm_ceil_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister mul (SSERegister a, SSERegister b) { return { _mm_mul_ps (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister div (SSERegister a, SSERegister b) { return { _mm_div_ps (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister add (SSERegister a, SSERegister b) { return { _mm_add_ps (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sub (SSERegister a, SSERegister b) { return { _mm_sub_ps (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister max (SSERegister a, SSERegister b) { return { _mm_max_ps (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister min (SSERegister a, SSERegister b) { return { _mm_min_ps (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sqrt (SSERegister x)             { return { _mm_sqrt_ps (x.value) }; }
    /** Returns a register with the magnitudes of mag and the signs of sgn, like std::copysign. */
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister copysign (SSERegister mag, SSERegister sgn) { const auto signMask = _mm_set1_ps (float (-0.0)); return { _mm_or_ps (_mm_andnot_ps (signMask, mag.value), _mm_and_ps (signMask, sgn.value)) }; }
    
#if VCTR_APPLE
    // The Apple Accelerate vfp function collection contains some optimised math functions that can be directly called
    // on 128 bit float vectors and which are therefore compatible to __m128 arguments.
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister exp   (SSERegister x) { return { vexpf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister exp2  (SSERegister x) { return { vexp2f (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister expm1 (SSERegister x) { return { vexpm1f (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log   (SSERegister x) { return { vlogf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log1p (SSERegister x) { return { vlog1pf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log10 (SSERegister x) { return { vlog10f (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister logb  (SSERegister x) { return { vlogbf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log2  (SSERegister x) { return { vlog2f (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sin   (SSERegister x) { return { vsinf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister cos   (SSERegister x) { return { vcosf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister tan   (SSERegister x) { return { vtanf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sinh  (SSERegister x) { return { vsinhf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister cosh  (SSERegister x) { return { vcoshf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister tanh  (SSERegister x) { return { vtanhf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister asinh (SSERegister x) { return { vasinhf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister acosh (SSERegister x) { return { vacoshf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister asin  (SSERegister x) { return { vasinf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister acos  (SSERegister x) { return { vacosf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister atan  (SSERegister x) { return { vatanf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister atanh (SSERegister x) { return { vatanhf (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister pow   (SSERegister x, SSERegister y) { return { vpowf (x.value, y.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister pow   (SSERegister x, SSERegister<int32_t> y);
#elif VCTR_HAS_SVML
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister exp   (SSERegister x) { return { _mm_exp_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister exp2  (SSERegister x) { return { _mm_exp2_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister expm1 (SSERegister x) { return { _mm_expm1_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log   (SSERegister x) { return { _mm_log_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log1p (SSERegister x) { return { _mm_log1p_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log10 (SSERegister x) { return { _mm_log10_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister logb  (SSERegister x) { return { _mm_logb_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log2  (SSERegister x) { return { _mm_log2_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sin   (SSERegister x) { return { _mm_sin_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister cos   (SSERegister x) { return { _mm_cos_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister tan   (SSERegister x) { return { _mm_tan_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sinh  (SSERegister x) { return { _mm_sinh_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister cosh  (SSERegister x) { return { _mm_cosh_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister tanh  (SSERegister x) { return { _mm_tanh_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister asinh (SSERegister x) { return { _mm_asinh_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister acosh (SSERegister x) { return { _mm_acosh_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister asin  (SSERegister x) { return { _mm_asin_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister acos  (SSERegister x) { return { _mm_acos_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister atan  (SSERegister x) { return { _mm_atan_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister atanh (SSERegister x) { return { _mm_atanh_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister pow   (SSERegister x, SSERegister y) { return { _mm_pow_ps (x.value, y.value) }; }
#endif

    //==============================================================================
    // Type conversion
    /** Converts with the current rounding mode, which is round to nearest by default. */
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister<int32_t> convertToInt (SSERegister x);
    /** Converts with truncation towards zero, like a static_cast does. */
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister<int32_t> truncateToInt (SSERegister x);
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister<int32_t> reinterpretAsInt (SSERegister x);
    // clang-format on
};

template <>
struct SSERegister<double>
{
    static constexpr size_t numElements = 2;

    using NativeType = __m128d;
    __m128d value;

    //==============================================================================
    // Loading
    // clang-format off
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadUnaligned (const double* d)  { return { _mm_loadu_pd (d) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadAligned   (const double* d)  { return { _mm_load_pd (d) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister broadcast     (double x)         { return { _mm_load1_pd (&x) }; }

    //==============================================================================
    // Storing
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeUnaligned (double* d) const { _mm_storeu_pd (d, value); }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeAligned   (double* d) const { _mm_store_pd (d, value); }

    //==============================================================================
    // Generate Compare Masks
    // clang-format on
    template <CompareOp op>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister compare (SSERegister a, SSERegister b)
    {
        // The predicate based _mm_cmp_pd requires AVX, so we dispatch to the dedicated SSE compare functions
        if constexpr (op == CompareOp::less)
            return { _mm_cmplt_pd (a.value, b.value) };
        else if constexpr (op == CompareOp::lessOrEqual)
            return { _mm_cmple_pd (a.value, b.value) };
        else if constexpr (op == CompareOp::greater)
            return { _mm_cmpgt_pd (a.value, b.value) };
        else if constexpr (op == CompareOp::greaterOrEqual)
            return { _mm_cmpge_pd (a.value, b.value) };
        else if constexpr (op == CompareOp::equal)
            return { _mm_cmpeq_pd (a.value, b.value) };
        else
            return { _mm_cmpneq_pd (a.value, b.value) };
    }
    // clang-format off

    //==============================================================================
    // Bit Operations
    /** Evaluates a & (! b) - so b is negated. */
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseAndNot (SSERegister a, SSERegister b) { return { _mm_andnot_pd (b.value, a.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseAnd    (SSERegister a, SSERegister b) { return { _mm_and_pd (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseBlend  (SSERegister a, SSERegister b, SSERegister mask) { return { _mm_blendv_pd (a.value, b.value, mask.value) }; }

    //==============================================================================
    // Math
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister floor (SSERegister x)              { return { _mm_floor_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister ceil (SSERegister x)               { return { _mm_ceil_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister mul (SSERegister a, SSERegister b) { return { _mm_mul_pd (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister div (SSERegister a, SSERegister b) { return { _mm_div_pd (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister add (SSERegister a, SSERegister b) { return { _mm_add_pd (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sub (SSERegister a, SSERegister b) { return { _mm_sub_pd (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister max (SSERegister a, SSERegister b) { return { _mm_max_pd (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister min (SSERegister a, SSERegister b) { return { _mm_min_pd (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sqrt (SSERegister x)             { return { _mm_sqrt_pd (x.value) }; }
    /** Returns a register with the magnitudes of mag and the signs of sgn, like std::copysign. */
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister copysign (SSERegister mag, SSERegister sgn) { const auto signMask = _mm_set1_pd (double (-0.0)); return { _mm_or_pd (_mm_andnot_pd (signMask, mag.value), _mm_and_pd (signMask, sgn.value)) }; }

#if VCTR_HAS_SVML
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister exp   (SSERegister x) { return { _mm_exp_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister exp2  (SSERegister x) { return { _mm_exp2_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister expm1 (SSERegister x) { return { _mm_expm1_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log   (SSERegister x) { return { _mm_log_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log1p (SSERegister x) { return { _mm_log1p_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log10 (SSERegister x) { return { _mm_log10_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister logb  (SSERegister x) { return { _mm_logb_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister log2  (SSERegister x) { return { _mm_log2_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sin   (SSERegister x) { return { _mm_sin_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister cos   (SSERegister x) { return { _mm_cos_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister tan   (SSERegister x) { return { _mm_tan_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sinh  (SSERegister x) { return { _mm_sinh_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister cosh  (SSERegister x) { return { _mm_cosh_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister tanh  (SSERegister x) { return { _mm_tanh_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister asinh (SSERegister x) { return { _mm_asinh_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister acosh (SSERegister x) { return { _mm_acosh_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister asin  (SSERegister x) { return { _mm_asin_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister acos  (SSERegister x) { return { _mm_acos_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister atan  (SSERegister x) { return { _mm_atan_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister atanh (SSERegister x) { return { _mm_atanh_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister pow   (SSERegister x, SSERegister y) { return { _mm_pow_pd (x.value, y.value) }; }
#endif

    //==============================================================================
    // Type conversion
    VCTR_FORCEDINLINE VCTR_TARGET ("avx512vl") VCTR_TARGET ("avx512dq") static SSERegister<int64_t> convertToInt (SSERegister x);
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister<int64_t> reinterpretAsInt (SSERegister x);
    // clang-format on
};

template <>
struct SSERegister<int32_t>
{
    static constexpr size_t numElements = 4;

    using NativeType = __m128i;
    __m128i value;

    //==============================================================================
    // Loading
    // clang-format off
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadUnaligned (const int32_t* d)  { return { _mm_loadu_si128 (reinterpret_cast<const __m128i*> (d)) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadAligned   (const int32_t* d)  { return { _mm_load_si128 (reinterpret_cast<const __m128i*> (d)) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister broadcast     (int32_t x)         { return { _mm_set1_epi32 (x) }; }

    //==============================================================================
    // Storing
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeUnaligned (int32_t* d) const { _mm_storeu_si128 (reinterpret_cast<__m128i*> (d), value); }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeAligned (int32_t* d)   const { _mm_store_si128 (reinterpret_cast<__m128i*> (d), value); }

    //==============================================================================
    // Bit Operations
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseAnd (SSERegister a, SSERegister b) { return { _mm_castps_si128 (_mm_and_ps (_mm_castsi128_ps (a.value), _mm_castsi128_ps (b.value))) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseOr (SSERegister a, SSERegister b) { return { _mm_castps_si128 (_mm_or_ps (_mm_castsi128_ps (a.value), _mm_castsi128_ps (b.value))) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseBlend (SSERegister a, SSERegister b, SSERegister mask) { return { _mm_blendv_epi8 (a.value, b.value, mask.value) }; }

    //==============================================================================
    // Generate Compare Masks
    // clang-format on
    template <CompareOp op>
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister compare (SSERegister a, SSERegister b)
    {
        // SSE only offers less, greater and equal comparisons for integers, the others are derived from them
        const auto allBitsSet = _mm_set1_epi32 (-1);

        if constexpr (op == CompareOp::less)
            return { _mm_cmplt_epi32 (a.value, b.value) };
        else if constexpr (op == CompareOp::lessOrEqual)
            return { _mm_xor_si128 (_mm_cmpgt_epi32 (a.value, b.value), allBitsSet) };
        else if constexpr (op == CompareOp::greater)
            return { _mm_cmpgt_epi32 (a.value, b.value) };
        else if constexpr (op == CompareOp::greaterOrEqual)
            return { _mm_xor_si128 (_mm_cmplt_epi32 (a.value, b.value), allBitsSet) };
        else if constexpr (op == CompareOp::equal)
            return { _mm_cmpeq_epi32 (a.value, b.value) };
        else
            return { _mm_xor_si128 (_mm_cmpeq_epi32 (a.value, b.value), allBitsSet) };
    }
    // clang-format off

    //==============================================================================
    // Math
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister abs (SSERegister x)                { return { _mm_abs_epi32 (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister add (SSERegister a, SSERegister b) { return { _mm_add_epi32 (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sub (SSERegister a, SSERegister b) { return { _mm_sub_epi32 (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister max (SSERegister a, SSERegister b) { return { _mm_max_epi32 (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister min (SSERegister a, SSERegister b) { return { _mm_min_epi32 (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister mul (SSERegister a, SSERegister b) { return { _mm_mullo_epi32 (a.value, b.value) }; }

    //==============================================================================
    // Type conversion
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister<float> convertToFp (SSERegister x)     { return { _mm_cvtepi32_ps (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister<float> reinterpretAsFp (SSERegister x) { return { _mm_castsi128_ps (x.value) }; }
    // clang-format on
};

template <>
struct SSERegister<uint32_t>
{
    static constexpr size_t numElements = 4;

    using NativeType = __m128i;
    __m128i value;

    //==============================================================================
    // Loading
    // clang-format off
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadUnaligned (const uint32_t* d)  { return { _mm_loadu_si128 (reinterpret_cast<const __m128i*> (d)) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadAligned   (const uint32_t* d)  { return { _mm_load_si128 (reinterpret_cast<const __m128i*> (d)) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister broadcast     (uint32_t x)         { return { _mm_set1_epi32 ((int32_t) x) }; }

    //==============================================================================
    // Storing
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeUnaligned (uint32_t* d) const { _mm_storeu_si128 (reinterpret_cast<__m128i*> (d), value); }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeAligned (uint32_t* d)   const { _mm_store_si128 (reinterpret_cast<__m128i*> (d), value); }

    //==============================================================================
    // Bit Operations

    //==============================================================================
    // Math
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister add (SSERegister a, SSERegister b) { return { _mm_add_epi32 (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sub (SSERegister a, SSERegister b) { return { _mm_sub_epi32 (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister max (SSERegister a, SSERegister b) { return { _mm_max_epu32 (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister min (SSERegister a, SSERegister b) { return { _mm_min_epu32 (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister mul (SSERegister a, SSERegister b) { return { _mm_mullo_epi32 (a.value, b.value) }; }
    // clang-format on
};

template <>
struct SSERegister<int64_t>
{
    static constexpr size_t numElements = 2;

    using NativeType = __m128i;
    __m128i value;

    //==============================================================================
    // Loading
    // clang-format off
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadUnaligned (const int64_t* d)  { return { _mm_loadu_si128 (reinterpret_cast<const __m128i*> (d)) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadAligned   (const int64_t* d)  { return { _mm_load_si128 (reinterpret_cast<const __m128i*> (d)) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister broadcast     (int64_t x)         { return { _mm_set1_epi64x (x) }; }

    //==============================================================================
    // Storing
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeUnaligned (int64_t* d) const { _mm_storeu_si128 (reinterpret_cast<__m128i*> (d), value); }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeAligned (int64_t* d)   const { _mm_store_si128 (reinterpret_cast<__m128i*> (d), value); }

    //==============================================================================
    // Bit Operations
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseAnd (SSERegister a, SSERegister b) { return { _mm_castpd_si128 (_mm_and_pd (_mm_castsi128_pd (a.value), _mm_castsi128_pd (b.value))) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister bitwiseOr (SSERegister a, SSERegister b) { return { _mm_castpd_si128 (_mm_or_pd (_mm_castsi128_pd (a.value), _mm_castsi128_pd (b.value))) }; }

    //==============================================================================
    // Math
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister add (SSERegister a, SSERegister b) { return { _mm_add_epi64 (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sub (SSERegister a, SSERegister b) { return { _mm_sub_epi64 (a.value, b.value) }; }

    //==============================================================================
    // Type conversion
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister<double> convertToFp (SSERegister x)     { return { _mm_cvtepi64_pd (x.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister<double> reinterpretAsFp (SSERegister x) { return { _mm_castsi128_pd (x.value) }; }
    // clang-format on
};

template <>
struct SSERegister<uint64_t>
{
    static constexpr size_t numElements = 2;

    using NativeType = __m128i;
    __m128i value;

    //==============================================================================
    // Loading
    // clang-format off
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadUnaligned (const uint64_t* d)  { return { _mm_loadu_si128 (reinterpret_cast<const __m128i*> (d)) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister loadAligned   (const uint64_t* d)  { return { _mm_load_si128 (reinterpret_cast<const __m128i*> (d)) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister broadcast     (uint64_t x)         { return { _mm_set1_epi64x ((int64_t) x) }; }

    //==============================================================================
    // Storing
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeUnaligned (uint64_t* d) const { _mm_storeu_si128 (reinterpret_cast<__m128i*> (d), value); }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") void storeAligned (uint64_t* d)   const { _mm_store_si128 (reinterpret_cast<__m128i*> (d), value); }

    //==============================================================================
    // Bit Operations

    //==============================================================================
    // Math
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister add (SSERegister a, SSERegister b) { return { _mm_add_epi64 (a.value, b.value) }; }
    VCTR_FORCEDINLINE VCTR_TARGET ("sse4.1") static SSERegister sub (SSERegister a, SSERegister b) { return { _mm_sub_epi64 (a.value, b.value) }; }
    // clang-format on
};

inline SSERegister<int32_t> SSERegister<float>::convertToInt (SSERegister x)      { return { _mm_cvtps_epi32 (x.value) }; }
inline SSERegister<int32_t> SSERegister<float>::truncateToInt (SSERegister x)     { return { _mm_cvttps_epi32 (x.value) }; }
inline SSERegister<int32_t> SSERegister<float>::reinterpretAsInt (SSERegister x)  { return { _mm_castps_si128 (x.value) }; }
inline SSERegister<int64_t> SSERegister<double>::convertToInt (SSERegister x)     { return { _mm_cvtpd_epi64 (x.value) }; }
inline SSERegister<int64_t> SSERegister<double>::reinterpretAsInt (SSERegister x) { return { _mm_castpd_si128 (x.value) }; }
    
    
#if VCTR_APPLE
inline SSERegister<float> SSERegister<float>::pow (SSERegister<float> x, SSERegister<int32_t> y) { return { vipowf (x.value, y.value) }; }
#endif

#endif

} // namespace vctr
