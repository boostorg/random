/* test_extreme_value_distribution.cpp
 *
 * Copyright Steven Watanabe 2010
 * Distributed under the Boost Software License, Version 1.0. (See
 * accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * $Id$
 *
 */

#include <boost/random/extreme_value_distribution.hpp>
#include <limits>

#define BOOST_RANDOM_DISTRIBUTION boost::random::extreme_value_distribution<>
#define BOOST_RANDOM_ARG1 a
#define BOOST_RANDOM_ARG2 b
#define BOOST_RANDOM_ARG1_DEFAULT 1.0
#define BOOST_RANDOM_ARG2_DEFAULT 1.0
#define BOOST_RANDOM_ARG1_VALUE 7.5
#define BOOST_RANDOM_ARG2_VALUE 0.25

#define BOOST_RANDOM_DIST0_MIN -(std::numeric_limits<double>::infinity)()
#define BOOST_RANDOM_DIST0_MAX (std::numeric_limits<double>::infinity)()
#define BOOST_RANDOM_DIST1_MIN -(std::numeric_limits<double>::infinity)()
#define BOOST_RANDOM_DIST1_MAX (std::numeric_limits<double>::infinity)()
#define BOOST_RANDOM_DIST2_MIN -(std::numeric_limits<double>::infinity)()
#define BOOST_RANDOM_DIST2_MAX (std::numeric_limits<double>::infinity)()

#define BOOST_RANDOM_TEST1_PARAMS (-100.0)
#define BOOST_RANDOM_TEST1_MAX 0

#define BOOST_RANDOM_TEST2_PARAMS (100.0)
#define BOOST_RANDOM_TEST2_MIN 0

#include "test_distribution.ipp"

// An engine whose first output is min(), which makes uniform_01 return exactly 0.
struct min_first_engine {
    typedef boost::uint32_t result_type;
    static result_type min BOOST_PREVENT_MACRO_SUBSTITUTION () { return 0; }
    static result_type max BOOST_PREVENT_MACRO_SUBSTITUTION () { return 0xFFFFFFFFu; }
    min_first_engine() : calls(0) {}
    result_type operator()() { return calls++ == 0 ? 0 : 0x80000000u; }
    int calls;
};

template<class RealType>
void check_finite_at_engine_min() {
    min_first_engine eng;
    RealType val = boost::random::extreme_value_distribution<RealType>()(eng);
    BOOST_TEST(val > -(std::numeric_limits<RealType>::max)());
    BOOST_TEST(val < (std::numeric_limits<RealType>::max)());
}

BOOST_AUTO_TEST_CASE(test_engine_min) {
    check_finite_at_engine_min<double>();
    check_finite_at_engine_min<float>();

    // 48271^-1 mod (2^31 - 1): the first output of this minstd_rand is 1 == min().
    boost::random::minstd_rand rng(1899818559u);
    double val = boost::random::extreme_value_distribution<>()(rng);
    BOOST_TEST(val > -(std::numeric_limits<double>::max)());
    BOOST_TEST(val < (std::numeric_limits<double>::max)());
}
