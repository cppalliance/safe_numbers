// L06-F2-01 minimized. No harness headers.
//
// No operand of the shift is a compile-time constant: x, count and do_shift are parameters of
// a function with external linkage, and main derives them from argc.
//
// Expected, with or without BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT: the TU builds, and when
// run with no arguments it prints nothing and returns 0.
//   scale(7, 45, false) returns 7 (the shift is not executed)
//   scale(7, 45, true) throws std::overflow_error (45 >= 32, C.UINT.SHL.1)
//
// MIN_LO is the lower bound of the count type. 40U (default) makes every count in the domain
// fail; 0U is the control, where the domain [0, 50] also holds valid counts.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef MIN_LO
#  define MIN_LO 40U
#endif

using count_type = bounded_uint<MIN_LO, 50U>;

// External linkage: the body is compiled for unknown x, count and do_shift.
u32 scale(const u32 x, const count_type count, const bool do_shift)
{
    return do_shift ? x << static_cast<u32>(count) : x;
}

int main(int argc, char**)
{
    // argc == 1 when run with no arguments
    const auto raw_count {static_cast<std::uint8_t>(44 + argc)};
    const auto raw_x {static_cast<std::uint32_t>(6 + argc)};
    const count_type count {raw_count};
    const u32 x {raw_x};

    const auto kept {scale(x, count, argc > 1)};
    if (static_cast<std::uint32_t>(kept) != 7U)
    {
        std::printf("VIOLATION: scale(7, 45, false) returned %u, expected 7\n",
                    static_cast<unsigned>(static_cast<std::uint32_t>(kept)));
        return 1;
    }

    try
    {
        const auto shifted {scale(x, count, argc == 1)};
        std::printf("VIOLATION: scale(7, 45, true) returned %u, expected std::overflow_error\n",
                    static_cast<unsigned>(static_cast<std::uint32_t>(shifted)));
        return 1;
    }
    catch (const std::overflow_error&)
    {
        return 0;
    }
}
