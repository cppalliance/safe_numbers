// L02-F1-04 minimized. Brace construction of u128 / i128 from a constant the type cannot hold.
// Default build: the 128-bit forms compile, also as constexpr initializers; main checks the words.
// -DTWIN=1..4: the same form at 64 or 32 bits; each must fail to compile (language narrowing rule).
// Exit 1 and "VIOLATION" when a 128-bit form compiled and stored a value other than its argument.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>

#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

#ifdef TWIN

#if TWIN == 1
constexpr u64 t {-1};
#elif TWIN == 2
constexpr u32 t {3.9};
#elif TWIN == 3
constexpr u64 t {1e40};
#else
constexpr i64 t {1e40};
#endif

int main()
{
    return 0;
}

#else

constexpr u128 a {-1};
constexpr u128 b {3.9};
constexpr u128 c {1e40};
constexpr i128 d {1e40};

int main()
{
    const auto ra {static_cast<boost::int128::uint128>(a)};
    const auto rb {static_cast<boost::int128::uint128>(b)};
    const auto rc {static_cast<boost::int128::uint128>(c)};
    const auto rd {static_cast<boost::int128::int128>(d)};

    auto rc_main {0};

    // -1 is below 0; stored 2^128 - 1
    if (ra.high == UINT64_C(0xFFFFFFFFFFFFFFFF) && ra.low == UINT64_C(0xFFFFFFFFFFFFFFFF))
    {
        std::printf("VIOLATION: u128 {-1} compiles and holds 2^128 - 1\n");
        rc_main = 1;
    }

    // 3.9 is not an integer; stored 3
    if (rb.high == 0U && rb.low == 3U)
    {
        std::printf("VIOLATION: u128 {3.9} compiles and holds 3\n");
        rc_main = 1;
    }

    // 1e40 is above 2^128 - 1; stored 2^128 - 1
    if (rc.high == UINT64_C(0xFFFFFFFFFFFFFFFF) && rc.low == UINT64_C(0xFFFFFFFFFFFFFFFF))
    {
        std::printf("VIOLATION: u128 {1e40} compiles and holds 2^128 - 1\n");
        rc_main = 1;
    }

    // 1e40 is above 2^127 - 1; stored 2^127 - 1
    if (rd.high == INT64_C(0x7FFFFFFFFFFFFFFF) && rd.low == UINT64_C(0xFFFFFFFFFFFFFFFF))
    {
        std::printf("VIOLATION: i128 {1e40} compiles and holds 2^127 - 1\n");
        rc_main = 1;
    }

    if (rc_main == 0)
    {
        std::printf("compiled, but the stored words are not the ones recorded: "
                    "a=%016llx:%016llx b=%016llx:%016llx c=%016llx:%016llx d=%016llx:%016llx\n",
                    static_cast<unsigned long long>(ra.high), static_cast<unsigned long long>(ra.low),
                    static_cast<unsigned long long>(rb.high), static_cast<unsigned long long>(rb.low),
                    static_cast<unsigned long long>(rc.high), static_cast<unsigned long long>(rc.low),
                    static_cast<unsigned long long>(rd.high), static_cast<unsigned long long>(rd.low));
        return 3;
    }

    return rc_main;
}

#endif
