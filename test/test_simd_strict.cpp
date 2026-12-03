// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// A strict element type calls std::exit(EXIT_FAILURE) when any lane overflows.
// It is marked as run-fail in the Jamfile.

#include <boost/safe_numbers/simd.hpp>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<strict_u32, 4> lhs {[](const auto i)
    {
        return strict_u32{i == 2 ? std::numeric_limits<std::uint32_t>::max() : static_cast<std::uint32_t>(i)};
    }};

    const simd::vec<strict_u32, 4> rhs {strict_u32{1U}};

    // This should call std::exit(EXIT_FAILURE)
    const auto res {lhs + rhs};

    // Should never reach here
    static_cast<void>(res);
    return 0; // LCOV_EXCL_LINE
}
