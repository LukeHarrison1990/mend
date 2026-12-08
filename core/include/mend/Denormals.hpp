// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Luke Harrison and Mend contributors
#pragma once

// Flushes denormal (subnormal) floats to zero for the lifetime of the object,
// then restores the previous mode. As filters, reverb tails and smoothers
// decay towards silence their state becomes denormal, and on x86 processors
// (Intel Macs, Rosetta, most PCs) every operation on a denormal is dozens of
// times slower: an EQ processing silence after a click took 55 times longer.
// Hosts don't all set this mode for plugins, so each processing call does.

#if defined(__SSE__) || defined(_M_X64) || defined(_M_AMD64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 1)
#include <xmmintrin.h>
#define MEND_DENORMALS_X86 1
#elif defined(__aarch64__) || defined(_M_ARM64)
#define MEND_DENORMALS_ARM64 1
#endif

#include <cstdint>

namespace mend {

class ScopedNoDenormals {
public:
    ScopedNoDenormals() noexcept
    {
#if defined(MEND_DENORMALS_X86)
        saved_ = _mm_getcsr();
        _mm_setcsr(static_cast<unsigned>(saved_) | 0x8040u); // FTZ | DAZ
#elif defined(MEND_DENORMALS_ARM64) && (defined(__GNUC__) || defined(__clang__))
        std::uint64_t fpcr;
        __asm__ __volatile__("mrs %0, fpcr" : "=r"(fpcr));
        saved_ = fpcr;
        fpcr |= (1ull << 24); // FZ
        __asm__ __volatile__("msr fpcr, %0" : : "r"(fpcr));
#endif
    }

    ~ScopedNoDenormals() noexcept
    {
#if defined(MEND_DENORMALS_X86)
        _mm_setcsr(static_cast<unsigned>(saved_));
#elif defined(MEND_DENORMALS_ARM64) && (defined(__GNUC__) || defined(__clang__))
        const std::uint64_t fpcr = saved_;
        __asm__ __volatile__("msr fpcr, %0" : : "r"(fpcr));
#endif
    }

    ScopedNoDenormals(const ScopedNoDenormals&) = delete;
    ScopedNoDenormals& operator=(const ScopedNoDenormals&) = delete;

private:
    std::uint64_t saved_ = 0;
};

} // namespace mend
