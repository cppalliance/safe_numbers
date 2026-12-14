// Valid constant operations at the frontiers; must build with the compile-time checks on in any optimized mode.
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

template <typename T> constexpr T mk(long long v) { return T {static_cast<typename T::basis_type>(v)}; }
template <typename T> constexpr T mx() { return T {std::numeric_limits<typename T::basis_type>::max()}; }
template <typename T> constexpr T mn() { return T {std::numeric_limits<typename T::basis_type>::min()}; }

int g_n {0};
template <typename V> [[gnu::noinline]] void sink(const V&) { ++g_n; }

template <typename T>
void signed_ops()
{
    sink(mx<T>() + mk<T>(0));
    sink(mx<T>() + mn<T>());
    sink(mn<T>() + mx<T>());
    sink(mx<T>() - mx<T>());
    sink(mn<T>() - mn<T>());
    sink(mk<T>(-1) - mn<T>());
    sink(mk<T>(0) - mx<T>());
    sink(mx<T>() * mk<T>(1));
    sink(mn<T>() * mk<T>(1));
    sink(mx<T>() * mk<T>(-1));
    sink(mk<T>(0) * mn<T>());
    sink(mn<T>() / mk<T>(1));
    sink(mn<T>() / mk<T>(2));
    sink(mn<T>() / mn<T>());
    sink(mx<T>() / mk<T>(-1));
    sink((mn<T>() + mk<T>(1)) / mk<T>(-1));
    sink(mk<T>(0) / mk<T>(-1));
    sink(mn<T>() % mk<T>(2));
    sink(mn<T>() % mn<T>());
    sink(mx<T>() % mk<T>(-1));
    sink((mn<T>() + mk<T>(1)) % mk<T>(-1));
    sink(-mx<T>());
    sink(-(mn<T>() + mk<T>(1)));
    auto a {mx<T>() - mk<T>(1)};
    ++a;
    a -= mx<T>();
    a += mn<T>();
    a /= mk<T>(3);
    a %= mk<T>(7);
    a *= mk<T>(1);
    sink(a);
    sink(div<overflow_policy::throw_exception>(mn<T>(), mk<T>(1)));
    sink(add<overflow_policy::strict>(mn<T>(), mx<T>()));
    sink(strict_mul(mn<T>(), mk<T>(1)));
    sink(strict_div(mx<T>(), mk<T>(-1)));
    sink(strict_mod(mn<T>(), mk<T>(3)));
}

template <typename T>
void unsigned_ops()
{
    const int bits {std::numeric_limits<typename T::basis_type>::digits};
    sink(mx<T>() + mk<T>(0));
    sink((mx<T>() - mk<T>(1)) + mk<T>(1));
    sink(mx<T>() - mx<T>());
    sink(mk<T>(0) - mk<T>(0));
    sink(mx<T>() * mk<T>(1));
    sink(mk<T>(0) * mx<T>());
    sink((mx<T>() / mk<T>(2)) * mk<T>(2));
    sink(mx<T>() / mk<T>(1));
    sink(mk<T>(0) / mx<T>());
    sink(mx<T>() % mx<T>());
    sink(mk<T>(0) % mk<T>(1));
    sink(mk<T>(1) << mk<T>(bits - 2));
    sink(mk<T>(0) << mk<T>(bits - 1));
    sink((mx<T>() >> mk<T>(1)) << mk<T>(0));
    sink(mx<T>() >> mk<T>(bits - 1));
    auto a {mx<T>() - mk<T>(1)};
    ++a;
    a -= mx<T>();
    a += mx<T>();
    a /= mk<T>(3);
    a %= mk<T>(7);
    a <<= mk<T>(1);
    a >>= mk<T>(1);
    sink(a);
    sink(div<overflow_policy::throw_exception>(mx<T>(), mk<T>(1)));
    sink(sub<overflow_policy::strict>(mx<T>(), mx<T>()));
    sink(strict_shl(mk<T>(1), mk<T>(bits - 2)));
    sink(strict_shr(mx<T>(), mk<T>(bits - 1)));
    sink(ipow(mk<T>(2), mk<T>(bits - 1)));
    sink(div_ceil(mx<T>(), mk<T>(2)));
    sink(next_multiple_of(mk<T>(7), mk<T>(7)));
    sink(abs_diff(mk<T>(0), mx<T>()));
}

int main()
{
    signed_ops<i8>(); signed_ops<i16>(); signed_ops<i32>(); signed_ops<i64>(); signed_ops<i128>();
    signed_ops<strict_i8>(); signed_ops<strict_i16>(); signed_ops<strict_i32>(); signed_ops<strict_i64>(); signed_ops<strict_i128>();
    unsigned_ops<u8>(); unsigned_ops<u16>(); unsigned_ops<u32>(); unsigned_ops<u64>(); unsigned_ops<u128>();
    unsigned_ops<strict_u8>(); unsigned_ops<strict_u16>(); unsigned_ops<strict_u32>(); unsigned_ops<strict_u64>(); unsigned_ops<strict_u128>();
    std::printf("ran %d\n", g_n);
    return 0;
}
