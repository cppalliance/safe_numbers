// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// A strict element type calls std::exit(EXIT_FAILURE) when any lane divides min by -1.
// It is marked as run-fail in the Jamfile.

#include <boost/safe_numbers/simd.hpp>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<strict_i32, 4> lhs {[](const auto i)
    {
        return strict_i32{i == 2 ? std::numeric_limits<std::int32_t>::min() : static_cast<std::int32_t>(i)};
    }};

    const simd::vec<strict_i32, 4> rhs {strict_i32{-1}};

    // This should call std::exit(EXIT_FAILURE)
    const auto res {lhs / rhs};

    // Should never reach here
    static_cast<void>(res);
    return 0; // LCOV_EXCL_LINE
}
