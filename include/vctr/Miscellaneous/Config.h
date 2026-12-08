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

//==============================================================================
// Platform defines
//==============================================================================
#if defined(_WIN32) || defined(_WIN64)
#define VCTR_WINDOWS 1
#elif defined(LINUX) || defined(__linux__)
#define VCTR_LINUX 1
#elif defined(__APPLE_CPP__) || defined(__APPLE_CC__)
#define VCTR_APPLE 1
#elif defined(__wasm__)
#define VCTR_WASM 1
#endif

#ifndef VCTR_WINDOWS
#define VCTR_WINDOWS 0
#endif

#ifndef VCTR_LINUX
#define VCTR_LINUX 0
#endif

#ifndef VCTR_APPLE
#define VCTR_APPLE 0
#endif

#ifndef VCTR_WASM
#define VCTR_WASM 0
#endif

//==============================================================================
// CPU architecture defines
//==============================================================================
#if defined(__aarch64__) || defined(_M_ARM64)
#define VCTR_ARM 1
#define VCTR_X64 0
#define VCTR_MAX_SIMD_REGISTER_SIZE 16
#else
#define VCTR_ARM 0
#define VCTR_X64 1
#define VCTR_MAX_SIMD_REGISTER_SIZE 32
#endif

//==============================================================================
// Compiler defines
//==============================================================================
#if defined(__clang__)
#define VCTR_CLANG 1
#define VCTR_COMPILER_NAME clang
#elif defined(__GNUC__)
#define VCTR_GCC 1
#define VCTR_COMPILER_NAME GCC
#elif defined(_MSC_VER)
#define VCTR_MSVC 1
#define VCTR_COMPILER_NAME MSVC
// Since Visual Studio 2019, there is builtin SVML support in MSVC
// https://devblogs.microsoft.com/cppblog/msvc-backend-updates-in-visual-studio-2019-preview-2/
#define VCTR_HAS_SVML (_MSC_VER >= 1921)
#endif

#ifndef VCTR_CLANG
#define VCTR_CLANG 0
#endif

#ifndef VCTR_GCC
#define VCTR_GCC 0
#endif

#ifndef VCTR_MSVC
#define VCTR_MSVC 0
#endif

#ifndef VCTR_HAS_SVML
#define VCTR_HAS_SVML 0
#endif

//==============================================================================
// Build type defines
//==============================================================================
#if defined(DEBUG) || defined(_DEBUG) || ! (defined(NDEBUG) || defined(_NDEBUG))
#define VCTR_DEBUG 1
#else
#define VCTR_DEBUG 0
#endif

//==============================================================================
// User supplied defines
//==============================================================================

/** Define this to 1 in case Intel IPP is available for x64 builds. Define it to 0 if you don't want to use IPP.

    If not defined, it will decide whether to use IPP or not depending on the result of __has_include (<ipp.h>)
 */
#ifndef VCTR_USE_IPP
#if __has_include(<ipp.h>)
#define VCTR_USE_IPP 1
#else
#define VCTR_USE_IPP 0
#endif
#endif

/** Define this to 1 in case gcem (https://github.com/kthohr/gcem) is available. The minimum required version is gcem 1.16.0.

    If not defined, it will decide whether to use gcem or not depending on the result of __has_include (<gcem.hpp>)
 */
#ifndef VCTR_USE_GCEM
#if __has_include(<gcem.hpp>)
#define VCTR_USE_GCEM 1
#else
#define VCTR_USE_GCEM 0
#endif
#endif

/** Define this to 0 in case you don't want vctr::Array to align its storage to the default SIMD memberAlignment for the type.

    By default this is enabled to gain some performance for math operations on numerical Arrays. If instances of vctr::Array
    are members of classes that are allocated on the heap, this requires the availability of aligned new and delete operators
    introduced in C++ 17 since the memberAlignment requirements are propagated to enclosing classes. However when building for macOS,
    aligned allocation and deallocation might not be available for pre 10.13 or 10.14 deployment targets depending on the llvm
    toolchain. For those cases or for cases where you want to trade memory efficiency over runtime performance you might
    consider disabling this feature.
 */
#ifndef VCTR_ALIGNED_ARRAY
#define VCTR_ALIGNED_ARRAY 1
#endif

#if VCTR_MSVC
#define VCTR_TARGET(arch)
#else
#define VCTR_TARGET(arch) __attribute__ ((target (arch)))
#endif

/** Qualifies a pointer as restrict, i.e. promises the compiler that the object it points to is only accessed through
    this pointer while it is in scope.

    Use it for pointer function parameters, which all supported compilers honour. Don't use __restrict directly: the
    macOS SDK defines __restrict as an empty macro in C++, which silently removes the qualifier.
 */
#if VCTR_MSVC
#define VCTR_RESTRICT __restrict
#else
#define VCTR_RESTRICT __restrict__
#endif

#if VCTR_WINDOWS && VCTR_X64
// This is needed for the CPU instruction set check found below
#include <intrin.h>
#endif

namespace vctr
{

struct CPUInstructionSets
{
    uint16_t sse4_1 : 1;

    uint16_t avx : 1;

    // Note: CPUs that support AVX2 always support FMA and AVX
    uint16_t avx2 : 1;

    // Note: CPUs that support FMA always support AVX
    uint16_t fma : 1;

    uint16_t neon : 1;
};

namespace detail
{
/** Returns true if the OS saves and restores the AVX register state on context switches.

    @param osxsave Bit 27 of ECX returned by CPUID leaf 1, set if the OS enabled XSAVE (and therefore xgetbv).
    @param xcr0    The value of the XCR0 register as returned by xgetbv (0). Ignored if osxsave is false.

    AVX is only safe to use if both the SSE (bit 1) and AVX (bit 2) state bits are set in XCR0. They are cleared if the
    OS disabled AVX, e.g. on Windows via bcdedit /set xsavedisable 1.
 */
constexpr bool osSupportsAVXState (bool osxsave, uint64_t xcr0)
{
    constexpr uint64_t sseAndAVXStateMask = 0x6;

    return osxsave && (xcr0 & sseAndAVXStateMask) == sseAndAVXStateMask;
}

/** Returns true if the OS saves and restores the AVX-512 register state on context switches.

    @param osxsave Bit 27 of ECX returned by CPUID leaf 1, set if the OS enabled XSAVE (and therefore xgetbv).
    @param xcr0    The value of the XCR0 register as returned by xgetbv (0). Ignored if osxsave is false.

    On top of the AVX state required by osSupportsAVXState, AVX-512 needs the opmask (bit 5), upper ZMM0-15 (bit 6) and
    ZMM16-31 (bit 7) state bits to be set in XCR0.
 */
constexpr bool osSupportsAVX512State (bool osxsave, uint64_t xcr0)
{
    constexpr uint64_t avx512StateMask = 0xe0;

    return osSupportsAVXState (osxsave, xcr0) && (xcr0 & avx512StateMask) == avx512StateMask;
}

constexpr CPUInstructionSets makeSupportedX64InstructionSets (bool sse4_1,
                                                              bool avx,
                                                              bool avx2,
                                                              bool fma,
                                                              bool osSupportsAVX)
{
    const bool supportedAVX = avx && osSupportsAVX;

    return {
        .sse4_1 = sse4_1,
        .avx = supportedAVX,
        .avx2 = avx2 && supportedAVX,
        .fma = fma && supportedAVX,
        .neon = false
    };
}
} // namespace detail

#if VCTR_WINDOWS && VCTR_X64
namespace detail
{
/** Implementation inspired by https://learn.microsoft.com/en-us/cpp/intrinsics/cpuid-cpuidex?redirectedfrom=MSDN&view=msvc-170 */
class X64InstructionSets
{
private:
    struct CPUFeatureFinder
    {
        CPUFeatureFinder()
        {
            std::array<int, 4> cpui;
            std::vector<std::array<int, 4>> data, extdata;

            // Calling __cpuid with 0x0 as the function_id argument
            // gets the number of the highest valid function ID.
            __cpuid (cpui.data(), 0);
            auto nIds = cpui[0];

            for (int i = 0; i <= nIds; ++i)
            {
                __cpuidex (cpui.data(), i, 0);
                data.push_back (cpui);
            }

            // load bitset with flags for function 0x00000001
            if (nIds >= 1)
            {
                f_1_ECX_ = data[1][2];
                f_1_EDX_ = data[1][3];

                if (f_1_ECX_[27])
                    xcr0_ = []() VCTR_TARGET ("xsave") -> uint64_t { return _xgetbv (0); }();
            }

            // load bitset with flags for function 0x00000007
            if (nIds >= 7)
            {
                f_7_EBX_ = data[7][1];
                f_7_ECX_ = data[7][2];
            }

            // Calling __cpuid with 0x80000000 as the function_id argument
            // gets the number of the highest valid extended ID.
            __cpuid (cpui.data(), 0x80000000);
            auto nExIds = cpui[0];

            for (int i = 0x80000000; i <= nExIds; ++i)
            {
                __cpuidex (cpui.data(), i, 0);
                extdata.push_back (cpui);
            }

            // load bitset with flags for function 0x80000001
            if (nExIds >= 0x80000001)
            {
                f_81_ECX_ = extdata[1][2];
                f_81_EDX_ = extdata[1][3];
            }
        };

        std::bitset<32> f_1_ECX_;
        std::bitset<32> f_1_EDX_;
        std::bitset<32> f_7_EBX_;
        std::bitset<32> f_7_ECX_;
        std::bitset<32> f_81_ECX_;
        std::bitset<32> f_81_EDX_;
        uint64_t xcr0_ = 0;
    };

    inline static const CPUFeatureFinder cpuFeatures;

public:
    static bool hasOSAVXSupport() { return osSupportsAVXState (cpuFeatures.f_1_ECX_[27], cpuFeatures.xcr0_); }
    static bool hasOSAVX512Support() { return osSupportsAVX512State (cpuFeatures.f_1_ECX_[27], cpuFeatures.xcr0_); }
    static bool hasSSE41() { return cpuFeatures.f_1_ECX_[19]; }
    static bool hasSSE42() { return cpuFeatures.f_1_ECX_[20]; }
    static bool hasAVX() { return cpuFeatures.f_1_ECX_[28]; }
    static bool hasAVX2() { return cpuFeatures.f_7_EBX_[5]; }
    static bool hasFMA() { return cpuFeatures.f_1_ECX_[12]; }
    static bool hasAVX512F() { return hasAVX() && hasOSAVX512Support() && cpuFeatures.f_7_EBX_[16]; }

private:
};
} // namespace detail

inline CPUInstructionSets getSupportedCPUInstructionSets()
{
    return detail::makeSupportedX64InstructionSets (detail::X64InstructionSets::hasSSE41(),
                                                    detail::X64InstructionSets::hasAVX(),
                                                    detail::X64InstructionSets::hasAVX2(),
                                                    detail::X64InstructionSets::hasFMA(),
                                                    detail::X64InstructionSets::hasOSAVXSupport());
}

#elif VCTR_ARM

constexpr CPUInstructionSets getSupportedCPUInstructionSets()
{
    return {
        .sse4_1 = false,
        .avx = false,
        .avx2 = false,
        .fma = false,
        .neon = true
    };
}

#else

inline CPUInstructionSets getSupportedCPUInstructionSets()
{
    __builtin_cpu_init();

    // GCC and Clang already include OS support in __builtin_cpu_supports.
    const bool avx = __builtin_cpu_supports ("avx");

    return detail::makeSupportedX64InstructionSets (__builtin_cpu_supports ("sse4.1"),
                                                    avx,
                                                    __builtin_cpu_supports ("avx2"),
                                                    __builtin_cpu_supports ("fma"),
                                                    avx);
}

#endif

namespace detail
{

/** Returns the number of settings that are defined to true */
template <bool... settings>
consteval size_t trueCount()
{
    return (size_t (settings) + ...);
}

} // namespace detail

struct Config
{
    static const inline auto supportedCPUInstructionSets = getSupportedCPUInstructionSets();

    //==============================================================================
    // Platform config
    //==============================================================================
    static constexpr bool platformWindows = VCTR_WINDOWS;

    static constexpr bool platformApple = VCTR_APPLE;

    static constexpr bool platformLinux = VCTR_LINUX;

    static constexpr bool platformWasm = VCTR_WASM;

    static_assert (detail::trueCount<platformWindows, platformApple, platformLinux, platformWasm>() == 1, "Unsupported platform or platform detection error");

    //==============================================================================
    // CPU architecture config
    //==============================================================================
    static constexpr bool archARM = VCTR_ARM;

    static constexpr bool archX64 = VCTR_X64;

    static_assert (detail::trueCount<archARM, archX64>() == 1, "Unsupported architecture or architecture detection error");

    //==============================================================================
    // Compiler config
    //==============================================================================
    static constexpr bool compilerClang = VCTR_CLANG;

    static constexpr bool compilerGCC = VCTR_GCC;

    static constexpr bool compilerMSVC = VCTR_MSVC;

    static_assert (detail::trueCount<compilerClang, compilerGCC, compilerMSVC>() == 1, "Unsupported compiler or compiler detection error");

    static constexpr bool hasSVML = VCTR_HAS_SVML;

    //==============================================================================
    // User supplied config
    //==============================================================================
    static constexpr bool hasIPP = VCTR_USE_IPP && archX64;

    static constexpr bool alignedArray = VCTR_ALIGNED_ARRAY;

    //==============================================================================
    // Auto generated config
    //==============================================================================
    static constexpr size_t maxSIMDRegisterSize = VCTR_MAX_SIMD_REGISTER_SIZE;
};

} // namespace vctr
