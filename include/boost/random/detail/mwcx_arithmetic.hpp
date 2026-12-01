/*
 * Copyright Sebastiano Vigna 2026.
 * Distributed under the Boost Software License, Version 1.0. (See
 * accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * See http://www.boost.org for most recent version including documentation.
 */

#ifndef BOOST_RANDOM_DETAIL_MWCX_ARITHMETIC_HPP
#define BOOST_RANDOM_DETAIL_MWCX_ARITHMETIC_HPP

#include <boost/config.hpp>
#include <array>
#include <cstddef>
#include <cstdint>

// The step of the generators with 64-bit digits needs the 128-bit result of
// a * x + c, where a, x, and c are 64-bit words. Defining
// BOOST_RANDOM_MWCX_PORTABLE_MUL forces the portable implementation, which
// is used when the compiler provides neither a 128-bit integer type nor a
// 64 x 64 -> 128-bit multiplication intrinsic (e.g., on 32-bit targets).
#if !defined(BOOST_RANDOM_MWCX_PORTABLE_MUL)
#  if defined(__SIZEOF_INT128__)
#    define BOOST_RANDOM_MWCX_HAS_INT128
#  elif defined(_MSC_VER) && (defined(_M_X64) || defined(_M_AMD64)) && !defined(_M_ARM64EC)
#    include <intrin.h>
#    pragma intrinsic(_umul128)
#    define BOOST_RANDOM_MWCX_HAS_UMUL128
#  elif defined(_MSC_VER) && (defined(_M_ARM64) || defined(_M_ARM64EC))
#    include <intrin.h>
#    define BOOST_RANDOM_MWCX_HAS_UMULH
#  endif
#endif

namespace boost {
namespace random {
namespace detail {

/**
 * Returns the lower 64 bits of a * x + c, and stores the upper 64 bits in hi.
 *
 * The sum cannot overflow 128 bits, as (2^64 - 1)^2 + 2^64 - 1 < 2^128.
 */
inline std::uint64_t mwcx_mul_add(const std::uint64_t a, const std::uint64_t x, const std::uint64_t c, std::uint64_t& hi) noexcept
{
#if defined(BOOST_RANDOM_MWCX_HAS_INT128)
    __extension__ typedef unsigned __int128 uint128_type;
    const uint128_type t = static_cast<uint128_type>(a) * x + c;
    hi = static_cast<std::uint64_t>(t >> 64);
    return static_cast<std::uint64_t>(t);
#elif defined(BOOST_RANDOM_MWCX_HAS_UMUL128)
    std::uint64_t h;
    const std::uint64_t l = _umul128(a, x, &h) + c;
    hi = h + (l < c);
    return l;
#elif defined(BOOST_RANDOM_MWCX_HAS_UMULH)
    const std::uint64_t l = a * x + c;
    hi = __umulh(a, x) + (l < c);
    return l;
#else
    // Schoolbook multiplication on 32-bit halves. The two halves of c are
    // added to the first two partial products: each partial product can
    // absorb two 32-bit addends without overflow, as
    // (2^32 - 1)^2 + 2 * (2^32 - 1) = 2^64 - 1.
    const std::uint64_t mask = UINT64_C(0xffffffff);
    const std::uint64_t a0 = a & mask, a1 = a >> 32, x0 = x & mask, x1 = x >> 32;
    const std::uint64_t t0 = a0 * x0 + (c & mask);
    const std::uint64_t t1 = a0 * x1 + (t0 >> 32) + (c >> 32);
    const std::uint64_t t2 = a1 * x0 + (t1 & mask);
    hi = a1 * x1 + (t1 >> 32) + (t2 >> 32);
    return (t2 << 32) | (t0 & mask);
#endif
}

// Minimal modular arithmetic on multiple-precision natural numbers, used by
// discard() and jump(). Numbers are little-endian arrays of N 64-bit words.
// Multiplication modulo m uses Montgomery's method on 32-bit limbs, so that
// 64-bit products suffice: it computes a * b / R mod m, where R = 2^(64 * N),
// and a number is in Montgomery form when it is multiplied by R modulo m.
// The modulus must satisfy R / 2 < m < R, and its lowest 32 bits must be
// ones, as it happens with the moduli a * b^k - 1 of these generators. This
// code was inspired by the CUDA implementation of these generators in
// NVIDIA's CCCL, for which Rory Mitchell suggested the method.

/** Returns whether a >= b. */
template <std::size_t N>
inline bool mwcx_ge(const std::array<std::uint64_t, N>& a, const std::array<std::uint64_t, N>& b) noexcept
{
    for (std::size_t i = N; i-- != 0;)
    {
        if (a[i] != b[i])
        {
            return a[i] > b[i];
        }
    }

    return true;
}

/** Returns whether 0 < s < m, that is, whether s is a valid state of an MWC generator with modulus m. */
template <std::size_t N>
inline bool mwcx_is_valid(const std::array<std::uint64_t, N>& s, const std::array<std::uint64_t, N>& m) noexcept
{
    bool nonzero = false;
    for (std::size_t i = 0; i < N; ++i)
    {
        nonzero |= s[i] != 0;
    }

    return nonzero && !mwcx_ge(s, m);
}

/** Returns the number of bits of the little-endian integer of n words held in x (zero for zero). */
inline std::size_t mwcx_bit_len(const std::uint64_t* x, std::size_t n) noexcept
{
    while (n != 0 && x[n - 1] == 0)
    {
        --n;
    }

    if (n == 0)
    {
        return 0;
    }

    std::size_t bits = 64 * n;
    for (std::uint64_t w = x[n - 1]; (w & (UINT64_C(1) << 63)) == 0; w <<= 1)
    {
        --bits;
    }

    return bits;
}

/** Returns the 32-bit limb of index i of a. */
template <std::size_t N>
inline std::uint32_t mwcx_limb(const std::array<std::uint64_t, N>& a, const std::size_t i) noexcept
{
    return static_cast<std::uint32_t>(a[i / 2] >> (i % 2 * 32));
}

/** Returns a * b / R mod m, where R = 2^(64 * N) and b < m (Montgomery multiplication). */
template <std::size_t N>
inline std::array<std::uint64_t, N> mwcx_mont_mul(const std::array<std::uint64_t, N>& a, const std::array<std::uint64_t, N>& b, const std::array<std::uint64_t, N>& m) noexcept
{
    std::uint32_t t[2 * N + 1] = {};
    for (std::size_t i = 0; i < 2 * N; ++i)
    {
        // t = (t + a_i * b + u * m) / 2^32, where u makes the division exact:
        // as m = -1 mod 2^32, u is the lowest limb of t + a_i * b
        const std::uint64_t ai = mwcx_limb(a, i);
        const std::uint64_t u = static_cast<std::uint32_t>(t[0] + ai * mwcx_limb(b, 0));
        std::uint64_t cb = 0, cm = 0;
        for (std::size_t j = 0; j < 2 * N; ++j)
        {
            cb += t[j] + ai * mwcx_limb(b, j);
            cm += static_cast<std::uint32_t>(cb) + u * mwcx_limb(m, j);
            if (j != 0)
            {
                t[j - 1] = static_cast<std::uint32_t>(cm);
            }

            cb >>= 32;
            cm >>= 32;
        }

        cb += t[2 * N] + cm;
        t[2 * N - 1] = static_cast<std::uint32_t>(cb);
        t[2 * N] = static_cast<std::uint32_t>(cb >> 32);
    }

    std::array<std::uint64_t, N> r;
    for (std::size_t i = 0; i < N; ++i)
    {
        r[i] = t[2 * i] | static_cast<std::uint64_t>(t[2 * i + 1]) << 32;
    }

    // The result is smaller than 2m, so one subtraction suffices; if it does
    // not fit N words, the subtraction wraps around to the correct value.
    if (t[2 * N] != 0 || mwcx_ge(r, m))
    {
        std::uint64_t borrow = 0;
        for (std::size_t i = 0; i < N; ++i)
        {
            const std::uint64_t d = r[i] - m[i];
            const std::uint64_t b0 = d > r[i];
            r[i] = d - borrow;
            borrow = b0 | (r[i] > d);
        }
    }

    return r;
}

/**
 * Returns base^n, where base and the result are in Montgomery form, and n is
 * the little-endian integer of len words held in exp.
 */
template <std::size_t N>
inline std::array<std::uint64_t, N> mwcx_mont_pow(const std::array<std::uint64_t, N>& base, const std::uint64_t* exp, const std::size_t len, const std::array<std::uint64_t, N>& m) noexcept
{
    // One in Montgomery form is R mod m = R - m (there is no carry, as m is odd)
    std::array<std::uint64_t, N> r;
    for (std::size_t i = 0; i < N; ++i)
    {
        r[i] = ~m[i];
    }

    ++r[0];
    std::array<std::uint64_t, N> b = base;
    // Right-to-left square-and-multiply
    const std::size_t bits = mwcx_bit_len(exp, len);
    for (std::size_t i = 0; i < bits; ++i)
    {
        if ((exp[i / 64] >> (i % 64)) & 1)
        {
            r = mwcx_mont_mul(r, b, m);
        }

        if (i + 1 < bits)
        {
            b = mwcx_mont_mul(b, b, m);
        }
    }

    return r;
}

} // namespace detail
} // namespace random
} // namespace boost

#endif // BOOST_RANDOM_DETAIL_MWCX_ARITHMETIC_HPP
