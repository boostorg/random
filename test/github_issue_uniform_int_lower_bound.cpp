/*
 * Copyright Matt Borland 2026.
 * Distributed under the Boost Software License, Version 1.0. (See
 * accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * uniform_int_distribution with a nonzero lower bound and a number of values
 * that is an integer power of the engine's range must stay inside [a, b].
 */

#include <boost/random/uniform_int_distribution.hpp>
#include <boost/random/uniform_int.hpp>
#include <boost/random/ranlux.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>

// Small engine with 256 outputs in [Min, Min + 255], so wider ranges need several draws
template <std::uint32_t Min>
class byte_engine
{
public:

    typedef std::uint32_t result_type;

    explicit byte_engine(std::uint32_t seed) : state_ {seed} {}

    static result_type min() { return Min; }
    static result_type max() { return Min + 255U; }

    result_type operator()()
    {
        state_ = state_ * 1664525U + 1013904223U;
        return Min + (state_ >> 24U);
    }

private:

    std::uint32_t state_;
};

// Draws a few hundred values and counts those outside [a, b]
template <typename T, typename Engine>
void check_range(Engine& eng, const T a, const T b)
{
    boost::random::uniform_int_distribution<T> dist {a, b};
    int out {0};
    int below_middle {0};
    const T middle {static_cast<T>(a + (b - a) / 2)};

    for (int i {0}; i < 500; ++i)
    {
        const T v {dist(eng)};

        if (v < a || v > b)
        {
            ++out;
        }
        else if (v < middle)
        {
            ++below_middle;
        }
    }

    BOOST_TEST_EQ(out, 0);

    // Values must use the whole range, not just one half of it
    BOOST_TEST(below_middle > 100 && below_middle < 400);
}

int main()
{
    // 2^48 values from a 24-bit engine
    {
        boost::random::ranlux24_base eng {42U};
        check_range<std::uint64_t>(eng, UINT64_C(1) << 48U, (UINT64_C(1) << 49U) - 1U);
    }

    // Same, signed, with a negative lower bound
    {
        boost::random::ranlux24_base eng {42U};
        check_range<std::int64_t>(eng, -(INT64_C(1) << 47U), (INT64_C(1) << 47U) - 1);
    }

    // 2^16 values from an 8-bit engine (two draws)
    {
        byte_engine<0U> eng {7U};
        check_range<std::uint32_t>(eng, 1000U, 1000U + 65535U);
    }

    // 2^16 values just above 2^16, so every unshifted value is out of range
    {
        byte_engine<0U> eng {7U};
        check_range<std::uint32_t>(eng, 1U << 16U, (1U << 17U) - 1U);
    }

    // 2^24 values from an 8-bit engine (three draws)
    {
        byte_engine<0U> eng {7U};
        check_range<std::uint32_t>(eng, 1U << 24U, (1U << 25U) - 1U);
    }

    // Engine with a nonzero minimum
    {
        byte_engine<10U> eng {7U};
        check_range<std::uint32_t>(eng, 100000U, 100000U + 65535U);
    }

    // Signed result type from the 8-bit engine
    {
        byte_engine<0U> eng {7U};
        check_range<std::int32_t>(eng, -32768, 32767);
    }

    // The older uniform_int shares the implementation
    {
        boost::random::ranlux24_base eng {42U};
        const std::uint64_t a {UINT64_C(1) << 48U};
        const std::uint64_t b {(UINT64_C(1) << 49U) - 1U};
        boost::uniform_int<std::uint64_t> dist {a, b};
        int out {0};

        for (int i {0}; i < 500; ++i)
        {
            const std::uint64_t v {dist(eng)};

            if (v < a || v > b)
            {
                ++out;
            }
        }

        BOOST_TEST_EQ(out, 0);
    }

    return boost::report_errors();
}
