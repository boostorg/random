/*
 * Copyright Christopher Zerafa 2026.
 * Distributed under the Boost Software License, Version 1.0. (See
 * accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * discrete_distribution.hpp must still compile when a template called `first`
 * is visible at its point of definition. Otherwise some compilers (e.g.
 * GCC 10) parse `a_iter->first < normalized_average` as the start of a
 * template argument list.
 */

#include <boost/core/lightweight_test.hpp>
#include <boost/assert.hpp>
#include <boost/random/uniform_01.hpp>
#include <boost/random/uniform_int_distribution.hpp>
#include <boost/random/detail/config.hpp>
#include <boost/random/detail/operators.hpp>
#include <boost/random/detail/vector_io.hpp>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

// Only the body of discrete_distribution.hpp may see this
template <class First, class... Others>
using first = First;

#include <boost/random/discrete_distribution.hpp>

int main()
{
    std::mt19937 gen;
    const std::vector<double> weights = {1.0, 2.0, 3.0, 4.0};
    boost::random::discrete_distribution<int, double> dist(weights.begin(), weights.end());

    for (int i = 0; i < 100; ++i)
    {
        const int value = dist(gen);
        BOOST_TEST(value >= 0 && value < 4);
    }

    return boost::report_errors();
}
