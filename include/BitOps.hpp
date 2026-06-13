#pragma once
#include <cstdint>

#if defined(_MSC_VER)
    #include <intrin.h>
#endif

namespace tz {

inline int clz32(uint32_t v) noexcept {
    if (v == 0) return 32;
#if defined(_MSC_VER)
    unsigned long idx = 0;
    _BitScanReverse(&idx, v);
    return 31 - static_cast<int>(idx);
#elif defined(__GNUC__) || defined(__clang__)
    return __builtin_clz(v);
#else
    int n = 0;
    while ((v & 0x80000000u) == 0) { ++n; v <<= 1; }
    return n;
#endif
}

inline int ctz32(uint32_t v) noexcept {
    if (v == 0) return 32;
#if defined(_MSC_VER)
    unsigned long idx = 0;
    _BitScanForward(&idx, v);
    return static_cast<int>(idx);
#elif defined(__GNUC__) || defined(__clang__)
    return __builtin_ctz(v);
#else
    int n = 0;
    while ((v & 1u) == 0) { ++n; v >>= 1; }
    return n;
#endif
}

inline int popcount32(uint32_t v) noexcept {
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
    return static_cast<int>(__popcnt(v));
#elif defined(__GNUC__) || defined(__clang__)
    return __builtin_popcount(v);
#else
    int n = 0;
    while (v) { v &= (v - 1); ++n; }
    return n;
#endif
}

inline uint32_t rotl32(uint32_t x, unsigned s) noexcept {
    s &= 31u;
    return s ? ((x << s) | (x >> (32u - s))) : x;
}

inline uint32_t mask32(unsigned mb, unsigned me) noexcept {
    mb &= 31u; me &= 31u;
    uint32_t mask = 0;
    if (mb <= me) {
        for (unsigned i = mb; i <= me; ++i) mask |= 0x80000000u >> i;
    } else {
        for (unsigned i = 0; i <= me; ++i) mask |= 0x80000000u >> i;
        for (unsigned i = mb; i < 32; ++i) mask |= 0x80000000u >> i;
    }
    return mask;
}

} // namespace tz
