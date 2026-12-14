#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <random>

using namespace boost::safe_numbers;
using U = boost::int128::uint128;
using I = boost::int128::int128;

template <class T, class E>
void probe(const char* what, E& eng, const T lo, const T hi)
{
    boost::random::uniform_int_distribution<T> d {lo, hi};
    int bad {0};
    int thrown {0};
    T first {lo};
    for (int i {0}; i < 1000; ++i)
    {
        try
        {
            const T v {d(eng)};
            if (v < lo || v > hi)
            {
                if (bad == 0) { first = v; }
                ++bad;
            }
        }
        catch (const std::exception&)
        {
            ++thrown;
        }
    }
    std::cout << what << ": out of range " << bad << " / 1000, threw " << thrown << ", first bad " << first << "\n";
}

int main()
{
    std::mt19937 e32 {42};
    std::mt19937_64 e64 {42};
    std::ranlux24_base e24 {42};
    std::independent_bits_engine<std::mt19937, 16, std::uint16_t> e16 {42};
    std::independent_bits_engine<std::mt19937, 8, std::uint8_t> e8 {42};
    probe<u128>("u128 [2^64, 2^65-1] mt19937", e32, u128 {U {1, 0}}, u128 {U {1, UINT64_MAX}});
    probe<u128>("u128 [2^64, 2^65-1] mt19937_64", e64, u128 {U {1, 0}}, u128 {U {1, UINT64_MAX}});
    probe<u128>("u128 [2^64, 2^65] mt19937", e32, u128 {U {1, 0}}, u128 {U {2, 0}});
    probe<u128>("u128 [1, 2^64] mt19937", e32, u128 {U {0, 1}}, u128 {U {1, 0}});
    probe<u128>("u128 [5, 2^64+4] mt19937", e32, u128 {U {0, 5}}, u128 {U {1, 4}});
    probe<i128>("i128 [-2^63, 2^63-1] mt19937", e32, i128 {I {-1, UINT64_C(0x8000000000000000)}}, i128 {I {0, UINT64_C(0x7FFFFFFFFFFFFFFF)}});
    probe<i128>("i128 [-2^63, 2^63-1] mt19937_64", e64, i128 {I {-1, UINT64_C(0x8000000000000000)}}, i128 {I {0, UINT64_C(0x7FFFFFFFFFFFFFFF)}});
    probe<i128>("i128 [-5, 2^64-6] mt19937", e32, i128 {I {-1, UINT64_C(0xFFFFFFFFFFFFFFFB)}}, i128 {I {0, UINT64_C(0xFFFFFFFFFFFFFFFA)}});
    probe<u64>("u64 [2^48, 2^49-1] ranlux24_base", e24, u64 {UINT64_C(1) << 48}, u64 {(UINT64_C(1) << 49) - 1});
    probe<u64>("u64 [2^32, 2^33-1] 16-bit engine", e16, u64 {UINT64_C(1) << 32}, u64 {(UINT64_C(1) << 33) - 1});
    probe<u32>("u32 [65536, 131071] 8-bit engine", e8, u32 {65536U}, u32 {131071U});
    probe<i32>("i32 [-32768, 32767] 8-bit engine", e8, i32 {-32768}, i32 {32767});
    probe<u16>("u16 [1, 256] 8-bit engine (control)", e8, u16 {1}, u16 {256});
    using b16 = bounded_uint<65536U, 131071U>;
    probe<b16>("bounded_uint<65536, 131071> 8-bit engine", e8, b16 {65536U}, b16 {131071U});
    // The plain Boost.Random distribution on builtin types, for comparison.
    {
        boost::random::uniform_int_distribution<std::uint32_t> d {65536U, 131071U};
        int bad {0};
        for (int i {0}; i < 1000; ++i)
        {
            const auto v {d(e8)};
            if (v < 65536U || v > 131071U) { ++bad; }
        }
        std::cout << "builtin uint32_t [65536, 131071] 8-bit engine: out of range " << bad << " / 1000\n";
    }
    return 0;
}
