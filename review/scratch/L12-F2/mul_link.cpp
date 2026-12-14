// Does a program that multiplies safe integers link on this target?
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

int main(int argc, char**)
{
    const auto n {static_cast<std::int64_t>(argc)};
#if defined(USE_I64)
    const i64 a {3000000000LL * n};
    const i64 b {-3LL * n};
    std::printf("i64: %lld\n", static_cast<long long>(static_cast<std::int64_t>(a * b)));
#endif
#if defined(USE_U64)
    const u64 c {5000000000ULL * static_cast<std::uint64_t>(n)};
    const u64 d {3ULL};
    std::printf("u64: %llu\n", static_cast<unsigned long long>(static_cast<std::uint64_t>(c * d)));
#endif
#if defined(USE_I32)
    const i32 e {static_cast<std::int32_t>(40000 * n)};
    const i32 f {-3};
    std::printf("i32: %d\n", static_cast<int>(static_cast<std::int32_t>(e * f)));
#endif
#if defined(USE_I128)
    const i128 g {boost::int128::int128{n} << 70};
    const i128 h {boost::int128::int128{-3}};
    std::printf("i128 high: %lld\n", static_cast<long long>(static_cast<boost::int128::int128>(g * h).high));
#endif
#if defined(USE_U128)
    const u128 p {boost::int128::uint128{static_cast<std::uint64_t>(n)} << 70};
    const u128 q {boost::int128::uint128{3U}};
    std::printf("u128 high: %llu\n", static_cast<unsigned long long>(static_cast<boost::int128::uint128>(p * q).high));
#endif
    return 0;
}
