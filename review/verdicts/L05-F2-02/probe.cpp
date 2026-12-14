// Validator probe: does __builtin_constant_p see a constant 128-bit class-type operand?
// Mirrors the guard shapes in compile_assert.hpp without using the library's checks.
#include <boost/int128.hpp>
#include <cstdint>
#include <cstdio>

using ub = boost::int128::uint128;

template <typename T>
[[gnu::always_inline]] inline int guard_on_comparison(const T d) { return __builtin_constant_p(d != 0U); }

template <typename T>
[[gnu::always_inline]] inline int guard_on_bool(const T d) { const bool nz {d != 0U}; return __builtin_constant_p(nz); }

[[gnu::always_inline]] inline int guard_on_operand(const ub d) { return __builtin_constant_p(d); }

[[gnu::always_inline]] inline int guard_on_words(const ub d) { return __builtin_constant_p(d.low) && __builtin_constant_p(d.high); }

int main()
{
    std::printf("u64  guard on comparison     : %d\n", guard_on_comparison(std::uint64_t{0U}));
    std::printf("u64  guard on precomputed bool: %d\n", guard_on_bool(std::uint64_t{0U}));
    std::printf("u128 guard on comparison     : %d\n", guard_on_comparison(ub{0U}));
    std::printf("u128 guard on precomputed bool: %d\n", guard_on_bool(ub{0U}));
    std::printf("u128 guard on operand itself : %d\n", guard_on_operand(ub{0U}));
    std::printf("u128 guard on its two words  : %d\n", guard_on_words(ub{0U}));
    return 0;
}
