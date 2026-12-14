// L04-F3 H1: strong guarantee after a throw (C.UINT.COMPOUND.2, C.SINT.COMPOUND.1,
// C.BOUNDED.COMPOUND.1, C.SIMD.STRONG.1), in constant evaluation (GCC -std=c++26) and at runtime.
// Each case returns 0 (no throw: test or library problem), 1 (threw, object unchanged), 2 (threw, object changed).

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
#include <array>

using namespace boost::safe_numbers;

struct thrower
{
    template <class T>
    constexpr auto on_error(error_kind, T, const char*) const -> T
    {
        throw 42;
    }
};

struct tally
{
    int cases {0};
    int nothrow {0};
    int changed {0};
    int first_bad {-1};
};

template <class T>
constexpr auto hide(const T v) -> T
{
    if (std::is_constant_evaluated())
    {
        return v;
    }
    return sn::opaque(v);
}

template <class T>
constexpr auto same(const T& a, const T& b) -> bool
{
    if constexpr (requires { typename T::mask_type; })
    {
        return all_of(a == b);
    }
    else
    {
        return a == b;
    }
}

template <class T, class F>
constexpr auto one(tally& t, const T x0, F f) -> void
{
    T x {x0};
    int r {0};
    try
    {
        f(x);
    }
    catch (...)
    {
        r = same(x, x0) ? 1 : 2;
    }
    if (r == 0)
    {
        ++t.nothrow;
        if (t.first_bad < 0) { t.first_bad = t.cases; }
    }
    if (r == 2)
    {
        ++t.changed;
        if (t.first_bad < 0) { t.first_bad = t.cases; }
    }
    ++t.cases;
}

template <class T>
using basis_of = typename T::basis_type;

template <class T>
constexpr auto mk(const long long v) -> T
{
    return T {hide(static_cast<basis_of<T>>(v))};
}

template <class T>
constexpr auto mx() -> T
{
    return T {hide(std::numeric_limits<basis_of<T>>::max())};
}

template <class T>
constexpr auto mn() -> T
{
    return T {hide(std::numeric_limits<basis_of<T>>::min())};
}

// Scalar forms whose failure is a plain throw in constant evaluation: + - * / % compound.
// all == true adds ++ -- and shifts (plain throw only when the handler itself throws).
template <class T>
constexpr auto scalar_cases(const bool all) -> tally
{
    tally t {};
    constexpr bool sgn {std::numeric_limits<basis_of<T>>::is_signed};

    one(t, mx<T>(), [](T& x) { x += mk<T>(1); });
    one(t, mn<T>(), [](T& x) { x -= mk<T>(1); });
    one(t, mx<T>(), [](T& x) { x *= mk<T>(2); });
    one(t, mk<T>(7), [](T& x) { x /= mk<T>(0); });
    one(t, mk<T>(7), [](T& x) { x %= mk<T>(0); });
    one(t, mx<T>(), [](T& x) { x /= mk<T>(0); });
    one(t, mx<T>(), [](T& x) { x %= mk<T>(0); });
    if constexpr (sgn)
    {
        one(t, mn<T>(), [](T& x) { x += mk<T>(-1); });
        one(t, mx<T>(), [](T& x) { x -= mk<T>(-1); });
        one(t, mn<T>(), [](T& x) { x *= mk<T>(-1); });
        one(t, mn<T>(), [](T& x) { x *= mk<T>(2); });
        one(t, mn<T>(), [](T& x) { x /= mk<T>(-1); });
        one(t, mn<T>(), [](T& x) { x %= mk<T>(-1); });
    }
    if (all)
    {
        one(t, mx<T>(), [](T& x) { ++x; });
        one(t, mx<T>(), [](T& x) { static_cast<void>(x++); });
        one(t, mn<T>(), [](T& x) { --x; });
        one(t, mn<T>(), [](T& x) { static_cast<void>(x--); });
        if constexpr (!sgn)
        {
            constexpr int n {std::numeric_limits<basis_of<T>>::digits};
            one(t, mk<T>(1), [](T& x) { x <<= mk<T>(n - 1); });
            one(t, mk<T>(3), [](T& x) { x <<= mk<T>(n); });
            one(t, mx<T>(), [](T& x) { x <<= mk<T>(0); });
            one(t, mx<T>(), [](T& x) { x >>= mk<T>(n); });
            one(t, mk<T>(5), [](T& x) { x >>= mk<T>(n + 3); });
        }
    }
    return t;
}

// sat_ types: only / and % by zero throw
template <class T>
constexpr auto sat_cases() -> tally
{
    tally t {};
    one(t, mk<T>(7), [](T& x) { x /= mk<T>(0); });
    one(t, mk<T>(7), [](T& x) { x %= mk<T>(0); });
    one(t, mx<T>(), [](T& x) { x /= mk<T>(0); });
    one(t, mn<T>(), [](T& x) { x %= mk<T>(0); });
    return t;
}

// SIMD: failing lane at position p, the other lanes would change if the result were stored
template <class T, int N>
constexpr auto lanes_with(const int p, const basis_of<T> bad, const basis_of<T> other) -> simd::vec<T, N>
{
    std::array<basis_of<T>, static_cast<std::size_t>(N)> a {};
    for (int i {0}; i < N; ++i)
    {
        a[static_cast<std::size_t>(i)] = hide(i == p ? bad : static_cast<basis_of<T>>(other + static_cast<basis_of<T>>(i)));
    }
    return simd::vec<T, N> {a};
}

template <class T, int N>
constexpr auto simd_cases(const bool all) -> tally
{
    using V = simd::vec<T, N>;
    using B = basis_of<T>;
    tally t {};
    constexpr bool sgn {std::numeric_limits<B>::is_signed};
    constexpr B bmax {std::numeric_limits<B>::max()};
    constexpr B bmin {std::numeric_limits<B>::min()};

    for (int p {0}; p < N; ++p)
    {
        one(t, lanes_with<T, N>(p, bmax, 10), [](V& x) { x += V {mk<T>(1)}; });
        one(t, lanes_with<T, N>(p, bmin, 10), [](V& x) { x -= V {mk<T>(1)}; });
        one(t, lanes_with<T, N>(p, bmax, 10), [](V& x) { x *= V {mk<T>(2)}; });
        if (all)
        {
            // the vector replay of / and % fails through BOOST_SAFE_NUMBERS_THROW_EXCEPTION (not catchable in constant evaluation)
            one(t, lanes_with<T, N>(p, 20, 30), [p](V& x) { x /= lanes_with<T, N>(p, 0, 2); });
            one(t, lanes_with<T, N>(p, 20, 30), [p](V& x) { x %= lanes_with<T, N>(p, 0, 2); });
        }
        one(t, lanes_with<T, N>(p, bmax, 10), [](V& x) { x += mk<T>(1); });
        one(t, lanes_with<T, N>(p, bmax, 10), [](V& x) { x *= mk<T>(2); });
        if constexpr (sgn)
        {
            if (all)
            {
                one(t, lanes_with<T, N>(p, bmin, 30), [p](V& x) { x /= lanes_with<T, N>(p, static_cast<B>(-1), 2); });
                one(t, lanes_with<T, N>(p, bmin, 30), [p](V& x) { x %= lanes_with<T, N>(p, static_cast<B>(-1), 2); });
            }
            one(t, lanes_with<T, N>(p, bmin, 30), [](V& x) { x *= V {mk<T>(-1)}; });
        }
        if (all)
        {
            one(t, lanes_with<T, N>(p, bmax, 10), [](V& x) { ++x; });
            one(t, lanes_with<T, N>(p, bmax, 10), [](V& x) { static_cast<void>(x++); });
            one(t, lanes_with<T, N>(p, bmin, 10), [](V& x) { --x; });
            one(t, lanes_with<T, N>(p, bmin, 10), [](V& x) { static_cast<void>(x--); });
            if constexpr (!sgn)
            {
                constexpr int n {std::numeric_limits<B>::digits};
                one(t, lanes_with<T, N>(p, 1, 1), [p](V& x) { x <<= lanes_with<T, N>(p, static_cast<B>(n - 1), 1); });
                one(t, lanes_with<T, N>(p, bmax, 1), [](V& x) { x <<= V {mk<T>(1)}; });
                one(t, lanes_with<T, N>(p, 9, 16), [p](V& x) { x >>= lanes_with<T, N>(p, static_cast<B>(n), 1); });
                one(t, lanes_with<T, N>(p, bmax, 1), [](V& x) { x <<= mk<T>(1); });
            }
        }
    }
    return t;
}

// Bounded types
using bu = bounded_uint<10U, 200U>;       // u8 basis
using bu0 = bounded_uint<0U, 100U>;       // u8 basis, contains 0
using bu16 = bounded_uint<1000U, 65535U>; // u16 basis, Max at the basis limit
using bu32 = bounded_uint<5U, 4294967290U>;
using bi = bounded_int<-100, 100>;        // i8 basis
using bi8 = bounded_int<-128, 127>;
using bi32 = bounded_int<-2000000000, 2000000000>;

template <class T>
constexpr auto bmk(const long long v) -> T
{
    using U = boost::safe_numbers::detail::underlying_type_t<T>;
    return T {hide(static_cast<U>(v))};
}

constexpr auto bounded_cases() -> tally
{
    tally t {};
    // basis overflow and in-basis but outside [Min, Max]
    one(t, bmk<bu>(150), [](bu& x) { x += bmk<bu>(100); });
    one(t, bmk<bu>(200), [](bu& x) { x += bmk<bu>(100); });
    one(t, bmk<bu>(50), [](bu& x) { x -= bmk<bu>(45); });
    one(t, bmk<bu>(10), [](bu& x) { x -= bmk<bu>(20); });
    one(t, bmk<bu>(20), [](bu& x) { x *= bmk<bu>(11); });
    one(t, bmk<bu>(20), [](bu& x) { x *= bmk<bu>(20); });
    one(t, bmk<bu>(100), [](bu& x) { x /= bmk<bu>(100); });
    one(t, bmk<bu>(200), [](bu& x) { ++x; });
    one(t, bmk<bu>(200), [](bu& x) { static_cast<void>(x++); });
    one(t, bmk<bu>(10), [](bu& x) { --x; });
    one(t, bmk<bu>(10), [](bu& x) { static_cast<void>(x--); });
    one(t, bmk<bu0>(50), [](bu0& x) { x /= bmk<bu0>(0); });
    one(t, bmk<bu0>(0), [](bu0& x) { --x; });
    one(t, bmk<bu0>(100), [](bu0& x) { ++x; });
    one(t, bmk<bu0>(60), [](bu0& x) { x += bmk<bu0>(50); });
    one(t, bmk<bu16>(65535), [](bu16& x) { ++x; });
    one(t, bmk<bu16>(65535), [](bu16& x) { x += bmk<bu16>(1000); });
    one(t, bmk<bu16>(1000), [](bu16& x) { --x; });
    one(t, bmk<bu16>(1000), [](bu16& x) { x *= bmk<bu16>(1000); });
    one(t, bmk<bu32>(4294967290LL), [](bu32& x) { x += bmk<bu32>(6); });
    one(t, bmk<bu32>(4294967290LL), [](bu32& x) { x *= bmk<bu32>(4294967290LL); });
    one(t, bmk<bu32>(5), [](bu32& x) { x -= bmk<bu32>(5); });
    one(t, bmk<bi>(100), [](bi& x) { x += bmk<bi>(1); });
    one(t, bmk<bi>(100), [](bi& x) { x += bmk<bi>(100); });
    one(t, bmk<bi>(-100), [](bi& x) { x -= bmk<bi>(1); });
    one(t, bmk<bi>(-100), [](bi& x) { x -= bmk<bi>(100); });
    one(t, bmk<bi>(50), [](bi& x) { x *= bmk<bi>(3); });
    one(t, bmk<bi>(50), [](bi& x) { x *= bmk<bi>(-3); });
    one(t, bmk<bi>(50), [](bi& x) { x /= bmk<bi>(0); });
    one(t, bmk<bi>(100), [](bi& x) { ++x; });
    one(t, bmk<bi>(100), [](bi& x) { static_cast<void>(x++); });
    one(t, bmk<bi>(-100), [](bi& x) { --x; });
    one(t, bmk<bi>(-100), [](bi& x) { static_cast<void>(x--); });
    one(t, bmk<bi8>(127), [](bi8& x) { ++x; });
    one(t, bmk<bi8>(-128), [](bi8& x) { --x; });
    one(t, bmk<bi8>(-128), [](bi8& x) { x /= bmk<bi8>(-1); });
    one(t, bmk<bi8>(-128), [](bi8& x) { x *= bmk<bi8>(-1); });
    one(t, bmk<bi8>(127), [](bi8& x) { x += bmk<bi8>(127); });
    one(t, bmk<bi32>(2000000000), [](bi32& x) { x += bmk<bi32>(2000000000); });
    one(t, bmk<bi32>(2000000000), [](bi32& x) { x += bmk<bi32>(1); });
    one(t, bmk<bi32>(-2000000000), [](bi32& x) { x *= bmk<bi32>(3); });
    return t;
}

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
using bf = bounded_float<-1.0, 1.0>;
using bff = bounded_float<1.0f, 100.0f>;
using bfbig = bounded_float<-1.7e308, 1.7e308>;

constexpr auto bfloat_cases(const bool all) -> tally
{
    tally t {};
    one(t, bf {hide(0.75)}, [](bf& x) { x += bf {hide(0.5)}; });
    one(t, bf {hide(-0.75)}, [](bf& x) { x -= bf {hide(0.5)}; });
    one(t, bf {hide(0.5)}, [](bf& x) { x /= bf {hide(0.25)}; });
    if (all)
    {
        // GCC does not fold a non-finite IEEE result (L04-F1-02), so these are runtime only
        one(t, bf {hide(0.5)}, [](bf& x) { x /= bf {hide(0.0)}; });
        one(t, bf {hide(0.0)}, [](bf& x) { x /= bf {hide(0.0)}; });
        one(t, bfbig {hide(1.5e308)}, [](bfbig& x) { x += bfbig {hide(1.5e308)}; });
        one(t, bfbig {hide(1.5e308)}, [](bfbig& x) { x *= bfbig {hide(10.0)}; });
        one(t, bfbig {hide(-1.5e308)}, [](bfbig& x) { x -= bfbig {hide(1.5e308)}; });
    }
    one(t, bff {hide(50.0f)}, [](bff& x) { x *= bff {hide(3.0f)}; });
    one(t, bff {hide(50.0f)}, [](bff& x) { x -= bff {hide(50.0f)}; });
    one(t, bff {hide(2.0f)}, [](bff& x) { x /= bff {hide(4.0f)}; });
    one(t, bfbig {hide(1.0e308)}, [](bfbig& x) { x += bfbig {hide(0.75e308)}; });
    return t;
}
#endif

static int g_bad {0};

static void report(const char* ctx, const char* name, const tally& t)
{
    std::printf("%-3s %-28s cases %4d nothrow %d changed %d\n", ctx, name, t.cases, t.nothrow, t.changed);
    if (t.changed != 0)
    {
        std::printf("VIOLATION: %s %s: %d cases left the object changed after a throw (first bad case index %d)\n", ctx, name, t.changed, t.first_bad);
        ++g_bad;
    }
    if (t.nothrow != 0)
    {
        std::printf("NOTE: %s %s: %d cases did not throw (first index %d)\n", ctx, name, t.nothrow, t.first_bad);
        ++g_bad;
    }
}

#if defined(__cpp_constexpr_exceptions) && !defined(SN_NO_CE)
#  define SN_CE 1
#else
#  define SN_CE 0
#endif

#define RUN_SCALAR(T, HT, ST)                                             \
    do                                                                    \
    {                                                                     \
        report("rt", #T " op=", scalar_cases<T>(false));                  \
        report("rt", #T " all", scalar_cases<T>(true));                   \
        report("rt", #HT " handler all", scalar_cases<HT>(true));         \
        report("rt", #ST " sat", sat_cases<ST>());                        \
    } while (false)

#define CE_SCALAR(T, HT, ST)                                              \
    do                                                                    \
    {                                                                     \
        static constexpr tally a {scalar_cases<T>(false)};                \
        static constexpr tally b {scalar_cases<HT>(true)};                \
        static constexpr tally c {sat_cases<ST>()};                       \
        report("ce", #T " op=", a);                                       \
        report("ce", #HT " handler all", b);                              \
        report("ce", #ST " sat", c);                                      \
    } while (false)

#define RUN_SIMD(T, HT, N)                                                \
    do                                                                    \
    {                                                                     \
        report("rt", "vec<" #T "," #N "> all", simd_cases<T, N>(true));   \
        report("rt", "vec<" #HT "," #N "> all", simd_cases<HT, N>(true)); \
    } while (false)

#define CE_SIMD(T, HT, N)                                                 \
    do                                                                    \
    {                                                                     \
        static constexpr tally a {simd_cases<T, N>(false)};               \
        static constexpr tally b {simd_cases<HT, N>(true)};               \
        report("ce", "vec<" #T "," #N "> op=", a);                        \
        report("ce", "vec<" #HT "," #N "> all", b);                       \
    } while (false)

int main()
{
    RUN_SCALAR(u8, basic_u8<thrower>, sat_u8);
    RUN_SCALAR(u16, basic_u16<thrower>, sat_u16);
    RUN_SCALAR(u32, basic_u32<thrower>, sat_u32);
    RUN_SCALAR(u64, basic_u64<thrower>, sat_u64);
    RUN_SCALAR(u128, basic_u128<thrower>, sat_u128);
    RUN_SCALAR(i8, basic_i8<thrower>, sat_i8);
    RUN_SCALAR(i16, basic_i16<thrower>, sat_i16);
    RUN_SCALAR(i32, basic_i32<thrower>, sat_i32);
    RUN_SCALAR(i64, basic_i64<thrower>, sat_i64);
    RUN_SCALAR(i128, basic_i128<thrower>, sat_i128);

    RUN_SIMD(u8, basic_u8<thrower>, 4);
    RUN_SIMD(u16, basic_u16<thrower>, 4);
    RUN_SIMD(u32, basic_u32<thrower>, 4);
    RUN_SIMD(u64, basic_u64<thrower>, 4);
    RUN_SIMD(i8, basic_i8<thrower>, 4);
    RUN_SIMD(i16, basic_i16<thrower>, 4);
    RUN_SIMD(i32, basic_i32<thrower>, 4);
    RUN_SIMD(i64, basic_i64<thrower>, 4);
    RUN_SIMD(u8, basic_u8<thrower>, 16);
    RUN_SIMD(i32, basic_i32<thrower>, 3);
    RUN_SIMD(u64, basic_u64<thrower>, 1);
    RUN_SIMD(i16, basic_i16<thrower>, 7);

#ifdef SN_PLANT
    {
        // planted fault: the object is changed before the throw, so the detector must report it
        tally t {};
        one(t, mk<u8>(5), [](u8& x) { x = mk<u8>(6); throw 1; });
        one(t, lanes_with<i32, 4>(1, 7, 3), [](simd::vec<i32, 4>& x) { x = lanes_with<i32, 4>(1, 7, 4); throw 1; });
        report("rt", "planted", t);
    }
#endif
    report("rt", "bounded integers", bounded_cases());
#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
    report("rt", "bounded_float", bfloat_cases(true));
#endif

#if SN_CE
    CE_SCALAR(u8, basic_u8<thrower>, sat_u8);
    CE_SCALAR(u16, basic_u16<thrower>, sat_u16);
    CE_SCALAR(u32, basic_u32<thrower>, sat_u32);
    CE_SCALAR(u64, basic_u64<thrower>, sat_u64);
    CE_SCALAR(u128, basic_u128<thrower>, sat_u128);
    CE_SCALAR(i8, basic_i8<thrower>, sat_i8);
    CE_SCALAR(i16, basic_i16<thrower>, sat_i16);
    CE_SCALAR(i32, basic_i32<thrower>, sat_i32);
    CE_SCALAR(i64, basic_i64<thrower>, sat_i64);
    CE_SCALAR(i128, basic_i128<thrower>, sat_i128);

    CE_SIMD(u8, basic_u8<thrower>, 4);
    CE_SIMD(u16, basic_u16<thrower>, 4);
    CE_SIMD(u32, basic_u32<thrower>, 4);
    CE_SIMD(u64, basic_u64<thrower>, 4);
    CE_SIMD(i8, basic_i8<thrower>, 4);
    CE_SIMD(i16, basic_i16<thrower>, 4);
    CE_SIMD(i32, basic_i32<thrower>, 4);
    CE_SIMD(i64, basic_i64<thrower>, 4);
    CE_SIMD(u8, basic_u8<thrower>, 16);
    CE_SIMD(i32, basic_i32<thrower>, 3);

    {
        static constexpr tally a {bounded_cases()};
        report("ce", "bounded integers", a);
#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
        static constexpr tally b {bfloat_cases(false)};
        report("ce", "bounded_float", b);
#endif
    }
#else
    std::printf("constexpr side not built (no __cpp_constexpr_exceptions)\n");
#endif

    std::printf("%s\n", g_bad == 0 ? "RESULT: clean" : "RESULT: PROBLEMS");
    return g_bad == 0 ? 0 : 1;
}
