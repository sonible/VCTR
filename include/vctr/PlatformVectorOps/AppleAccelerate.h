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

namespace vctr::platform_vec_ops
{

template <class T>
class AppleAccelerate
{
};

#if VCTR_APPLE

template <>
class AppleAccelerate<float>
{
public:
    //==============================================================================
    // vForce functions
    //==============================================================================
    // clang-format off
    static void abs      (const float* src,                    float* dst, int len) { vvfabsf (dst, src, &len); }
    static void ln       (const float* src,                    float* dst, int len) { vvlogf (dst, src, &len); }
    static void log10    (const float* src,                    float* dst, int len) { vvlog10f (dst, src, &len); }
    static void log2     (const float* src,                    float* dst, int len) { vvlog2f (dst, src, &len); }
    static void exp      (const float* src,                    float* dst, int len) { vvexpf (dst, src, &len); }
    static void exp2     (const float* src,                    float* dst, int len) { vvexp2f (dst, src, &len); }
    static void pow      (const float* base, const float* exp, float* dst, int len) { vvpowf (dst, exp, base, &len); }
    static void sqrt     (const float* src,                    float* dst, int len) { vvsqrtf (dst, src, &len); }
    static void sin      (const float* src,                    float* dst, int len) { vvsinf (dst, src, &len); }
    static void cos      (const float* src,                    float* dst, int len) { vvcosf (dst, src, &len); }
    static void tan      (const float* src,                    float* dst, int len) { vvtanf (dst, src, &len); }
    static void asin     (const float* src,                    float* dst, int len) { vvasinf (dst, src, &len); }
    static void acos     (const float* src,                    float* dst, int len) { vvacosf (dst, src, &len); }
    static void atan     (const float* src,                    float* dst, int len) { vvatanf (dst, src, &len); }
    static void sinh     (const float* src,                    float* dst, int len) { vvsinhf (dst, src, &len); }
    static void cosh     (const float* src,                    float* dst, int len) { vvcoshf (dst, src, &len); }
    static void tanh     (const float* src,                    float* dst, int len) { vvtanhf (dst, src, &len); }
    static void asinh    (const float* src,                    float* dst, int len) { vvasinhf (dst, src, &len); }
    static void acosh    (const float* src,                    float* dst, int len) { vvacoshf (dst, src, &len); }
    static void atanh    (const float* src,                    float* dst, int len) { vvatanhf (dst, src, &len); }
    static void copysign (const float* src, const float* sign, float* dst, int len) { vvcopysignf (dst, src, sign, &len); }
    // clang-format on

    //==============================================================================
    // vDSP functions
    //==============================================================================
    // clang-format off
    static void abs  (const float* src,                          float* dst, size_t len) { vDSP_vabs (src, 1, dst, 1, len); }
    static void add  (const float* srcA, const float* srcB,      float* dst, size_t len) { vDSP_vadd (srcA, 1, srcB, 1, dst, 1, len); }
    static void add  (const float* srcA, float srcB,             float* dst, size_t len) { vDSP_vsadd (srcA, 1, &srcB, dst, 1, len); }
    static void sub  (const float* srcA, const float* srcB,      float* dst, size_t len) { vDSP_vsub (srcB, 1, srcA, 1, dst, 1, len); }
    static void mul  (const float* srcA, const float* srcB,      float* dst, size_t len) { vDSP_vmul (srcA, 1, srcB, 1, dst, 1, len); }
    static void mul  (const float* srcA, float srcB,             float* dst, size_t len) { vDSP_vsmul (srcA, 1, &srcB, dst, 1, len); }
    static void div  (const float* srcA, const float* srcB,      float* dst, size_t len) { vDSP_vdiv (srcB, 1, srcA, 1, dst, 1, len); }
    static void div  (const float* srcA, float srcB,             float* dst, size_t len) { vDSP_vsdiv (srcA, 1, &srcB, dst, 1, len); }
    static void div  (float srcA, const float* srcB,             float* dst, size_t len) { vDSP_svdiv (&srcA, srcB, 1, dst, 1, len); }

    static void multiplyAdd (const float* srcA, float srcB, float srcC, float* dst, size_t len)              { vDSP_vsmsa (srcA, 1, &srcB, &srcC, dst, 1, len); }
    static void multiplyAdd (const float* srcA, const float* srcB, const float* srcC, float* dst, size_t len) { vDSP_vma (srcA, 1, srcB, 1, srcC, 1, dst, 1, len); }
    static void multiplyAdd (const float* srcA, float srcB,        const float* srcC, float* dst, size_t len) { vDSP_vsma (srcA, 1, &srcB, srcC, 1, dst, 1, len); }

    static void clampLow (const float* src, float thresh,     float* dst, size_t len) { vDSP_vthr (src, 1, &thresh, dst, 1, len); }
    static void clamp    (const float* src, float l, float h, float* dst, size_t len) { vDSP_vclip (src, 1, &l, &h, dst, 1, len); }
    static void square   (const float* src,                   float* dst, size_t len) { vDSP_vsq (src, 1, dst, 1, len); }
    static void max      (const float* srcA, const float* srcB, float* dst, size_t len) { vDSP_vmax (srcA, 1, srcB, 1, dst, 1, len); }
    static void min      (const float* srcA, const float* srcB, float* dst, size_t len) { vDSP_vmin (srcA, 1, srcB, 1, dst, 1, len); }

    static void intToFloat (const int32_t* src,  float* dst, size_t len) { vDSP_vflt32 (src, 1, dst, 1, len); }
    static void intToFloat (const uint32_t* src, float* dst, size_t len) { vDSP_vfltu32 (src, 1, dst, 1, len); }

    static float max        (const float* src, size_t len) { float r; vDSP_maxv (src, 1, &r, len); return r; }
    static float min        (const float* src, size_t len) { float r; vDSP_minv (src, 1, &r, len); return r; }
    static float maxAbs     (const float* src, size_t len) { float r; vDSP_maxmgv (src, 1, &r, len); return r; }
    static float minAbs     (const float* src, size_t len) { float r; vDSP_minmgv (src, 1, &r, len); return r; }
    static float sum        (const float* src, size_t len) { float r; vDSP_sve (src, 1, &r, len); return r; }
    static float mean       (const float* src, size_t len) { float r; vDSP_meanv (src, 1, &r, len); return r; }
    static float meanSquare (const float* src, size_t len) { float r; vDSP_measqv (src, 1, &r, len); return r; }
    static float rms        (const float* src, size_t len) { float r; vDSP_rmsqv (src, 1, &r, len); return r; }
    // clang-format on
};

template <>
class AppleAccelerate<double>
{
public:
    //==============================================================================
    // vForce functions
    //==============================================================================
    // clang-format off
    static void abs      (const double* src,                     double* dst, int len) { vvfabs (dst, src, &len); }
    static void ln       (const double* src,                     double* dst, int len) { vvlog (dst, src, &len); }
    static void log10    (const double* src,                     double* dst, int len) { vvlog10 (dst, src, &len); }
    static void log2     (const double* src,                     double* dst, int len) { vvlog2 (dst, src, &len); }
    static void exp      (const double* src,                     double* dst, int len) { vvexp (dst, src, &len); }
    static void exp2     (const double* src,                     double* dst, int len) { vvexp2 (dst, src, &len); }
    static void pow      (const double* base, const double* exp, double* dst, int len) { vvpow (dst, exp, base, &len); }
    static void sqrt     (const double* src,                     double* dst, int len) { vvsqrt (dst, src, &len); }
    static void sin      (const double* src,                     double* dst, int len) { vvsin (dst, src, &len); }
    static void cos      (const double* src,                     double* dst, int len) { vvcos (dst, src, &len); }
    static void tan      (const double* src,                     double* dst, int len) { vvtan (dst, src, &len); }
    static void asin     (const double* src,                     double* dst, int len) { vvasin (dst, src, &len); }
    static void acos     (const double* src,                     double* dst, int len) { vvacos (dst, src, &len); }
    static void atan     (const double* src,                     double* dst, int len) { vvatan (dst, src, &len); }
    static void sinh     (const double* src,                     double* dst, int len) { vvsinh (dst, src, &len); }
    static void cosh     (const double* src,                     double* dst, int len) { vvcosh (dst, src, &len); }
    static void tanh     (const double* src,                     double* dst, int len) { vvtanh (dst, src, &len); }
    static void asinh    (const double* src,                     double* dst, int len) { vvasinh (dst, src, &len); }
    static void acosh    (const double* src,                     double* dst, int len) { vvacosh (dst, src, &len); }
    static void atanh    (const double* src,                     double* dst, int len) { vvatanh (dst, src, &len); }
    static void copysign (const double* src, const double* sign, double* dst, int len) { vvcopysign (dst, src, sign, &len); }
    // clang-format on

    //==============================================================================
    // vDSP functions
    //==============================================================================
    // clang-format off
    static void abs (const double* src,                             double* dst, size_t len) { vDSP_vabsD (src, 1, dst, 1, len); }
    static void add (const double* srcA,  const double* srcB,       double* dst, size_t len) { vDSP_vaddD (srcA, 1, srcB, 1, dst, 1, len); }
    static void add (const double* srcA,  double srcB,              double* dst, size_t len) { vDSP_vsaddD (srcA, 1, &srcB, dst, 1, len); }
    static void sub (const double* srcA,  const double* srcB,       double* dst, size_t len) { vDSP_vsubD (srcB, 1, srcA, 1, dst, 1, len); }
    static void mul (const double* srcA,  const double* srcB,       double* dst, size_t len) { vDSP_vmulD (srcA, 1, srcB, 1, dst, 1, len); }
    static void mul (const double* srcA,  double srcB,              double* dst, size_t len) { vDSP_vsmulD (srcA, 1, &srcB, dst, 1, len); }
    static void div (const double* srcA,  const double* srcB,       double* dst, size_t len) { vDSP_vdivD (srcB, 1, srcA, 1, dst, 1, len); }
    static void div (const double* srcA,  double srcB,              double* dst, size_t len) { vDSP_vsdivD (srcA, 1, &srcB, dst, 1, len); }
    static void div (double srcA,  const double* srcB,              double* dst, size_t len) { vDSP_svdivD (&srcA, srcB, 1, dst, 1, len); }

    static void multiplyAdd (const double* srcA, double srcB, double srcC, double* dst, size_t len) { vDSP_vsmsaD (srcA, 1, &srcB, &srcC, dst, 1, len); }
    static void multiplyAdd (const double* srcA, const double* srcB, const double* srcC, double* dst, size_t len) { vDSP_vmaD (srcA, 1, srcB, 1, srcC, 1, dst, 1, len); }
    static void multiplyAdd (const double* srcA, double srcB,        const double* srcC, double* dst, size_t len) { vDSP_vsmaD (srcA, 1, &srcB, srcC, 1, dst, 1, len); }
    // clang-format on

    static void clampLow (const double* src, double thresh,      double* dst, size_t len) { vDSP_vthrD (src, 1, &thresh, dst, 1, len); }
    static void clamp    (const double* src, double l, double h, double* dst, size_t len) { vDSP_vclipD (src, 1, &l, &h, dst, 1, len); }
    static void square   (const double* src,                     double* dst, size_t len) { vDSP_vsqD (src, 1, dst, 1, len); }
    static void max      (const double* srcA, const double* srcB, double* dst, size_t len) { vDSP_vmaxD (srcA, 1, srcB, 1, dst, 1, len); }
    static void min      (const double* srcA, const double* srcB, double* dst, size_t len) { vDSP_vminD (srcA, 1, srcB, 1, dst, 1, len); }

    static void intToFloat (const int32_t* src, double* dst, size_t len)
    {
        VCTR_ASSERT ((void*) src != (void*) dst);
        vDSP_vflt32D (src, 1, dst, 1, len);
    }

    static void intToFloat (const uint32_t* src, double* dst, size_t len)
    {
        VCTR_ASSERT ((void*) src != (void*) dst);
        vDSP_vfltu32D (src, 1, dst, 1, len);
    }

    static double max        (const double* src, size_t len) { double r; vDSP_maxvD (src, 1, &r, len); return r; }
    static double min        (const double* src, size_t len) { double r; vDSP_minvD (src, 1, &r, len); return r; }
    static double maxAbs     (const double* src, size_t len) { double r; vDSP_maxmgvD (src, 1, &r, len); return r; }
    static double minAbs     (const double* src, size_t len) { double r; vDSP_minmgvD (src, 1, &r, len); return r; }
    static double sum        (const double* src, size_t len) { double r; vDSP_sveD (src, 1, &r, len); return r; }
    static double mean       (const double* src, size_t len) { double r; vDSP_meanvD (src, 1, &r, len); return r; }
    static double meanSquare (const double* src, size_t len) { double r; vDSP_measqvD (src, 1, &r, len); return r; }
    static double rms        (const double* src, size_t len) { double r; vDSP_rmsqvD (src, 1, &r, len); return r; }
};

template <>
class AppleAccelerate<std::complex<float>>
{
private:
    // clang-format off
    static auto       sp (std::complex<float>* c)        { return DSPSplitComplex { reinterpret_cast<float*> (c), reinterpret_cast<float*> (c) + 1 }; }
    static const auto sp (const std::complex<float>* c)  { return sp (const_cast<std::complex<float>*> (c)); }
    static auto       sp (std::complex<float>& c)        { return DSPSplitComplex { &reinterpret_cast<float&> (c), &reinterpret_cast<float&> (c) + 1 }; }
    static const auto sp (const std::complex<float>& c)  { return sp (const_cast<std::complex<float>&> (c)); }
    // clang-format on

public:
    //==============================================================================
    // vDSP functions
    //==============================================================================
    static void abs (const std::complex<float>* src, float* dst, size_t len)
    {
        auto s = sp (src);
        vDSP_zvabs (&s, 2, dst, 1, len);
    }

    static void add (const std::complex<float>* srcA, const std::complex<float>* srcB, std::complex<float>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_zvadd (&sa, 2, &sb, 2, &d, 2, len);
    }

    static void add (const std::complex<float>* srcA, std::complex<float> srcB, std::complex<float>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_vsadd (sa.realp, 2, sb.realp, d.realp, 2, len);
        vDSP_vsadd (sa.imagp, 2, sb.imagp, d.imagp, 2, len);
    }

    static void sub (const std::complex<float>* srcA, const std::complex<float>* srcB, std::complex<float>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_zvsub (&sa, 2, &sb, 2, &d, 2, len);
    }

    static void mul (const std::complex<float>* srcA, const std::complex<float>* srcB, std::complex<float>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_zvmul (&sa, 2, &sb, 2, &d, 2, len, 1);
    }

    static void mul (const std::complex<float>* srcA, std::complex<float> srcB, std::complex<float>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_zvzsml (&sa, 2, &sb, &d, 2, len);
    }

    static void multiplyAdd (const std::complex<float>* srcA, const std::complex<float>* srcB, const std::complex<float>* srcC, std::complex<float>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto sc = sp (srcC);
        auto d = sp (dst);
        vDSP_zvma (&sa, 2, &sb, 2, &sc, 2, &d, 2, len);
    }

    static void div (const std::complex<float>* srcA, const std::complex<float>* srcB, std::complex<float>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_zvdiv (&sb, 2, &sa, 2, &d, 2, len);
    }

    /** Divides by multiplying with the reciprocal of srcB, so results can differ slightly from an element-wise division. */
    static void div (const std::complex<float>* srcA, std::complex<float> srcB, std::complex<float>* dst, size_t len)
    {
        mul (srcA, std::complex<float> (1) / srcB, dst, len);
    }

    static void conj (const std::complex<float>* src, std::complex<float>* dst, size_t len)
    {
        auto s = sp (src);
        auto d = sp (dst);
        vDSP_zvconj (&s, 2, &d, 2, len);
    }

    static void angle (const std::complex<float>* src, float* dst, size_t len)
    {
        auto s = sp (src);
        vDSP_zvphas (&s, 2, dst, 1, len);
    }

    static void powerSpectrum (const std::complex<float>* src, float* dst, size_t len)
    {
        auto s = sp (src);
        vDSP_zvmags (&s, 2, dst, 1, len);
    }

    /** Sums up the real and imaginary parts separately as strided real vectors. */
    static std::complex<float> sum (const std::complex<float>* src, size_t len)
    {
        const auto* s = reinterpret_cast<const float*> (src);
        float re, im;
        vDSP_sve (s, 2, &re, len);
        vDSP_sve (s + 1, 2, &im, len);
        return { re, im };
    }

    /** Computes the mean of the real and imaginary parts separately as strided real vectors. */
    static std::complex<float> mean (const std::complex<float>* src, size_t len)
    {
        const auto* s = reinterpret_cast<const float*> (src);
        float re, im;
        vDSP_meanv (s, 2, &re, len);
        vDSP_meanv (s + 1, 2, &im, len);
        return { re, im };
    }

    static void realImagToComplex (const float* real, const float* imag, std::complex<float>* dst, size_t len)
    {
        const DSPSplitComplex s { const_cast<float*> (real), const_cast<float*> (imag) };
        vDSP_ztoc (&s, 1, reinterpret_cast<DSPComplex*> (dst), 2, len);
    }

    //==============================================================================
    // BLAS functions
    //==============================================================================

    static void copyReal (const std::complex<float>* src, float* dst, int len) { cblas_scopy (len, reinterpret_cast<const float*> (src), 2, dst, 1); }
    static void copyImag (const std::complex<float>* src, float* dst, int len) { cblas_scopy (len, reinterpret_cast<const float*> (src) + 1, 2, dst, 1); }
    static void copyRealToComplex (const float* src, std::complex<float>* dst, int len) { cblas_scopy (len, src, 1, reinterpret_cast<float*> (dst), 2); }
};

template <>
class AppleAccelerate<std::complex<double>>
{
private:
    // clang-format off
    static auto       sp (std::complex<double>* c)        { return DSPDoubleSplitComplex { reinterpret_cast<double*> (c), reinterpret_cast<double*> (c) + 1}; }
    static const auto sp (const std::complex<double>* c)  { return sp (const_cast<std::complex<double>*> (c)); }
    static auto       sp (std::complex<double>& c)        { return DSPDoubleSplitComplex { &reinterpret_cast<double&> (c), &reinterpret_cast<double&> (c) + 1 }; }
    static const auto sp (const std::complex<double>& c)  { return sp (const_cast<std::complex<double>&> (c)); }
    // clang-format on

public:
    //==============================================================================
    // vDSP functions
    //==============================================================================
    static void abs (const std::complex<double>* src, double* dst, size_t len)
    {
        auto sc = sp (src);
        vDSP_zvabsD (&sc, 2, dst, 1, len);
    }

    static void add (const std::complex<double>* srcA, const std::complex<double>* srcB, std::complex<double>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_zvaddD (&sa, 2, &sb, 2, &d, 2, len);
    }

    static void add (const std::complex<double>* srcA, std::complex<double> srcB, std::complex<double>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_vsaddD (sa.realp, 2, sb.realp, d.realp, 2, len);
        vDSP_vsaddD (sa.imagp, 2, sb.imagp, d.imagp, 2, len);
    }

    static void sub (const std::complex<double>* srcA, const std::complex<double>* srcB, std::complex<double>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_zvsubD (&sa, 2, &sb, 2, &d, 2, len);
    }

    static void mul (const std::complex<double>* srcA, const std::complex<double>* srcB, std::complex<double>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_zvmulD (&sa, 2, &sb, 2, &d, 2, len, 1);
    }

    static void mul (const std::complex<double>* srcA, std::complex<double> srcB, std::complex<double>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_zvzsmlD (&sa, 2, &sb, &d, 2, len);
    }

    static void multiplyAdd (const std::complex<double>* srcA, const std::complex<double>* srcB, const std::complex<double>* srcC, std::complex<double>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto sc = sp (srcC);
        auto d = sp (dst);
        vDSP_zvmaD (&sa, 2, &sb, 2, &sc, 2, &d, 2, len);
    }

    static void div (const std::complex<double>* srcA, const std::complex<double>* srcB, std::complex<double>* dst, size_t len)
    {
        auto sa = sp (srcA);
        auto sb = sp (srcB);
        auto d = sp (dst);
        vDSP_zvdivD (&sb, 2, &sa, 2, &d, 2, len);
    }

    /** Divides by multiplying with the reciprocal of srcB, so results can differ slightly from an element-wise division. */
    static void div (const std::complex<double>* srcA, std::complex<double> srcB, std::complex<double>* dst, size_t len)
    {
        mul (srcA, std::complex<double> (1) / srcB, dst, len);
    }

    static void conj (const std::complex<double>* src, std::complex<double>* dst, size_t len)
    {
        auto s = sp (src);
        auto d = sp (dst);
        vDSP_zvconjD (&s, 2, &d, 2, len);
    }

    static void angle (const std::complex<double>* src, double* dst, size_t len)
    {
        auto s = sp (src);
        vDSP_zvphasD (&s, 2, dst, 1, len);
    }

    static void powerSpectrum (const std::complex<double>* src, double* dst, size_t len)
    {
        auto s = sp (src);
        vDSP_zvmagsD (&s, 2, dst, 1, len);
    }

    /** Sums up the real and imaginary parts separately as strided real vectors. */
    static std::complex<double> sum (const std::complex<double>* src, size_t len)
    {
        const auto* s = reinterpret_cast<const double*> (src);
        double re, im;
        vDSP_sveD (s, 2, &re, len);
        vDSP_sveD (s + 1, 2, &im, len);
        return { re, im };
    }

    /** Computes the mean of the real and imaginary parts separately as strided real vectors. */
    static std::complex<double> mean (const std::complex<double>* src, size_t len)
    {
        const auto* s = reinterpret_cast<const double*> (src);
        double re, im;
        vDSP_meanvD (s, 2, &re, len);
        vDSP_meanvD (s + 1, 2, &im, len);
        return { re, im };
    }

    static void realImagToComplex (const double* real, const double* imag, std::complex<double>* dst, size_t len)
    {
        const DSPDoubleSplitComplex s { const_cast<double*> (real), const_cast<double*> (imag) };
        vDSP_ztocD (&s, 1, reinterpret_cast<DSPDoubleComplex*> (dst), 2, len);
    }

    //==============================================================================
    // BLAS functions
    //==============================================================================

    static void copyReal (const std::complex<double>* src, double* dst, int len) { cblas_dcopy (len, reinterpret_cast<const double*> (src), 2, dst, 1); }
    static void copyImag (const std::complex<double>* src, double* dst, int len) { cblas_dcopy (len, reinterpret_cast<const double*> (src) + 1, 2, dst, 1); }
    static void copyRealToComplex (const double* src, std::complex<double>* dst, int len) { cblas_dcopy (len, src, 1, reinterpret_cast<double*> (dst), 2); }
};

#endif
} // namespace vctr::platform_vec_ops
