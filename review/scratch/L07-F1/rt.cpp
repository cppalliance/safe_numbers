// Bit pattern round trip through construction, copy, by-value call and conversion
// (C.FLOAT.TYPES.1, C.CONV.FLOAT.1), every f32 pattern and random f64 patterns.
#include <boost/safe_numbers/floats.hpp>
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <bit>
#include <cstdint>
#include <cstdio>
#include <random>
#include <type_traits>

using namespace boost::safe_numbers;

template <class T> [[gnu::noinline]] T pass(T v) { return v; }
template <class T> struct holder { T a; T b; };
template <class T> [[gnu::noinline]] holder<T> make(const T x) { return holder<T> {x, x}; }

template <class T, class U>
long long check(const U bits)
{
    using F = typename T::basis_type;
    const F raw {std::bit_cast<F>(sn::opaque(bits))};
    const T a {raw};
    T b {};
    b = a;
    const T c {pass(b)};
    const auto h {make(c)};
    const U out {std::bit_cast<U>(static_cast<F>(h.b))};
    const U direct {std::bit_cast<U>(h.a)};   // object representation
    return (out != bits ? 1 : 0) + (direct != bits ? 1 : 0);
}

template <class T, class U>
void props(const char* name)
{
    using F = typename T::basis_type;
    static_assert(std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T> && sizeof(T) == sizeof(F) && alignof(T) == alignof(F));
    static_assert(std::bit_cast<U>(static_cast<F>(T {})) == 0, "default is +0");
    static_assert(noexcept(T {F {}}) && noexcept(static_cast<F>(T {})));
    (void)name;
}

int main()
{
    props<f32, std::uint32_t>("f32"); props<f64, std::uint64_t>("f64"); props<sat_f32, std::uint32_t>("sat_f32"); props<sat_f64, std::uint64_t>("sat_f64");
    props<basic_f32<sn::recording_handler>, std::uint32_t>("h32"); props<basic_f64<sn::recording_handler>, std::uint64_t>("h64");
    long long bad {0}, n {0};
    for (std::uint64_t b {0}; b <= 0xffffffffULL; ++b)
    {
        ++n;
        bad += check<f32, std::uint32_t>(static_cast<std::uint32_t>(b));
        if ((b & 0xfff) == 0) { bad += check<sat_f32, std::uint32_t>(static_cast<std::uint32_t>(b | 0x7f800001U)); bad += check<basic_f32<sn::recording_handler>, std::uint32_t>(static_cast<std::uint32_t>(b | 0xff800001U)); }
    }
    std::mt19937_64 g {8};
    for (long long i {0}; i < 200000000; ++i)
    {
        ++n;
        std::uint64_t b {g()};
        if ((i & 3) == 0) { b |= 0x7ff0000000000000ULL; }   // NaN and infinity patterns
        if ((i & 7) == 1) { b &= 0x800fffffffffffffULL; }   // subnormals and zeros
        bad += check<f64, std::uint64_t>(b);
        if ((i & 0xff) == 0) { bad += check<sat_f64, std::uint64_t>(b); bad += check<basic_f64<sn::recording_handler>, std::uint64_t>(b); }
    }
    std::printf("round trip: %lld patterns, %lld mismatches\n", n, bad);
    return bad == 0 ? 0 : 1;
}
