// L08-F1: integer vector operations with one compile time constant operand (visible to the
// optimizer) against the scalar loop with an opaque constant. Build with -DBASIS=std::uint8_t (etc).

#include "drv.hpp"

#ifndef BASIS
#  define BASIS std::uint8_t
#endif

using B = BASIS;
constexpr bool is_signed_basis {std::is_signed_v<B>};

template <auto P>
using elem_t = std::conditional_t<std::is_signed_v<B>,
                                  bsn::detail::signed_integer_basis<std::conditional_t<std::is_signed_v<B>, B, std::int8_t>, P>,
                                  bsn::detail::unsigned_integer_basis<std::conditional_t<std::is_signed_v<B>, std::uint8_t, B>, P>>;

using T_throw = elem_t<bsn::overflow_policy::throw_exception>;
using T_sat = elem_t<bsn::overflow_policy::saturate>;
using T_hand = elem_t<drv::sent_h{}>;

template <int N>
using input_t = std::pair<std::array<B, static_cast<std::size_t>(N)>, std::array<B, static_cast<std::size_t>(N)>>;

template <int N>
auto make_inputs(const std::size_t count) -> std::vector<input_t<N>>
{
    static constexpr auto e {sn::edges::int_edges<B>()};
    std::vector<input_t<N>> in {};
    drv::rng r {0xABCDEFULL + static_cast<std::uint64_t>(N) + sizeof(B)};
    using U = std::make_unsigned_t<B>;

    for (std::size_t k {}; k < count; ++k)
    {
        input_t<N> x {};
        for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
        {
            const auto mode {r.next() % 4U};
            if (mode == 0U || (k % 3U) == 0U)
            {
                x.first[i] = e.v[r.next() % e.n];
            }
            else if (mode == 1U)
            {
                x.first[i] = static_cast<B>(static_cast<U>(r.next() % 20U));
            }
            else
            {
                x.first[i] = static_cast<B>(static_cast<U>(r.next()));
            }
            x.second[i] = x.first[i];
        }
        in.push_back(x);
    }

    return in;
}

// C is the constant as a basis value; vexpr uses the vector a and the constant vector k,
// sexpr uses the scalar x and the scalar k
#define K(name, C, vexpr, sexpr) \
    drv::check_whole<T, N>(name " with constant " #C, tn, in, \
                           [](const auto& a, const auto&) { using namespace boost::safe_numbers; using namespace boost::safe_numbers::simd; const simd::vec<T, N> k {T{static_cast<B>(C)}}; return vexpr; }, \
                           [](drv::outcome& o, const std::array<T, static_cast<std::size_t>(N)>& a, const std::array<T, static_cast<std::size_t>(N)>&) \
                           { \
                               using namespace boost::safe_numbers; \
                               const T k {sn::opaque(static_cast<B>(C))}; \
                               for (const auto x : a) { drv::absorb(o, sexpr); } \
                           })

#define ALL_OPS(C) \
    K("a + k", C, a + k, x + k); \
    K("k + a", C, k + a, k + x); \
    K("a - k", C, a - k, x - k); \
    K("k - a", C, k - a, k - x); \
    K("a * k", C, a * k, x * k); \
    K("a / k", C, a / k, x / k); \
    K("k / a", C, k / a, k / x); \
    K("a % k", C, a % k, x % k); \
    K("k % a", C, k % a, k % x); \
    K("saturating_add", C, saturating_add(a, k), saturating_add(x, k)); \
    K("saturating_sub", C, saturating_sub(a, k), saturating_sub(x, k)); \
    K("saturating_sub k-a", C, saturating_sub(k, a), saturating_sub(k, x)); \
    K("saturating_mul", C, saturating_mul(a, k), saturating_mul(x, k)); \
    K("overflowing_add", C, overflowing_add(a, k), overflowing_add(x, k)); \
    K("overflowing_sub", C, overflowing_sub(a, k), overflowing_sub(x, k)); \
    K("overflowing_mul", C, overflowing_mul(a, k), overflowing_mul(x, k)); \
    K("checked_add", C, checked_add(a, k), checked_add(x, k)); \
    K("checked_mul", C, checked_mul(a, k), checked_mul(x, k)); \
    K("min", C, simd::min(a, k), std::min(x, k)); \
    K("max", C, simd::max(k, a), std::max(k, x)); \
    K("select <", C, simd::select(a < k, a, k), (x < k ? x : k)); \
    K("a == k", C, a == k, x == k); \
    K("a <= k", C, a <= k, x <= k)

#define UNSIGNED_OPS(C) \
    K("a << k", C, a << k, x << k); \
    K("k << a", C, k << a, k << x); \
    K("a >> k", C, a >> k, x >> k); \
    K("k >> a", C, k >> a, k >> x); \
    K("saturating_shl", C, saturating_shl(a, k), saturating_shl(x, k)); \
    K("overflowing_shl", C, overflowing_shl(a, k), overflowing_shl(x, k)); \
    K("overflowing_shl k<<a", C, overflowing_shl(k, a), overflowing_shl(k, x)); \
    K("a & k", C, a & k, x & k); \
    K("a ^ k", C, a ^ k, x ^ k)

template <class T, int N>
void run_type(const char* tn, const std::vector<input_t<N>>& in)
{
    constexpr auto mx {std::numeric_limits<B>::max()};
    constexpr auto mn {std::numeric_limits<B>::min()};
    constexpr auto digits {std::numeric_limits<B>::digits};

    ALL_OPS(0);
    ALL_OPS(1);
    ALL_OPS(2);
    ALL_OPS(3);
    ALL_OPS(16);
    ALL_OPS(mx);
    ALL_OPS(mx - 1);
    ALL_OPS(mx / 2 + 1);
    ALL_OPS(mn);
    ALL_OPS(digits);
    ALL_OPS(digits - 1);

    if constexpr (is_signed_basis)
    {
        ALL_OPS(-1);
        ALL_OPS(-2);
        ALL_OPS(mn + 1);
        K("-a (unused k)", 0, (static_cast<void>(k), -a), (static_cast<void>(k), -x));
    }
    else
    {
        UNSIGNED_OPS(0);
        UNSIGNED_OPS(1);
        UNSIGNED_OPS(2);
        UNSIGNED_OPS(mx);
        UNSIGNED_OPS(digits);
        UNSIGNED_OPS(digits - 1);
        UNSIGNED_OPS(mx / 2 + 1);
    }
}

template <int N>
void run_n()
{
    const auto in {make_inputs<N>(1500U)};
    run_type<T_throw, N>("throw", in);
    run_type<T_sat, N>("sat", in);
    run_type<T_hand, N>("handler", in);
    std::printf("done N=%d cases=%ld mismatches=%ld\n", N, drv::g_cases, drv::g_mismatches);
    std::fflush(stdout);
}

int main()
{
#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::printf("backend: std::simd\n");
#else
    std::printf("backend: array\n");
#endif

#ifdef NONE
    run_n<NONE>();
#else
#  ifndef NSEL
#    define NSEL 0
#  endif
#  if NSEL == 0
    run_n<static_cast<int>(16U / sizeof(B))>();
#  elif NSEL == 1
    run_n<3>();
    run_n<1>();
#  endif
#endif

    std::printf("TOTAL cases=%ld mismatches=%ld\n", drv::g_cases, drv::g_mismatches);
    return drv::g_mismatches == 0 ? 0 : 1;
}
