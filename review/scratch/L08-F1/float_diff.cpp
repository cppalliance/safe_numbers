// L08-F1: floating point simd::vec against the scalar loop. Build with -DBASIS=float or double.

#include "drv.hpp"
#include <bit>
#include <cmath>

#ifndef BASIS
#  define BASIS float
#endif

using B = BASIS;
using bits_t = std::conditional_t<sizeof(B) == 4, std::uint32_t, std::uint64_t>;

using T_throw = bsn::detail::float_basis<B, bsn::overflow_policy::throw_exception>;
using T_sat = bsn::detail::float_basis<B, bsn::overflow_policy::saturate>;
using T_hand = bsn::detail::float_basis<B, drv::sent_h{}>;

#define L2(expr) [](const auto& a, const auto& b) { using namespace boost::safe_numbers; using namespace boost::safe_numbers::simd; return expr; }

using pair_t = std::pair<B, B>;

static auto make_pool() -> std::vector<pair_t>
{
    std::vector<B> vals {};
    for (const auto e : sn::edges::float_edges<B>)
    {
        vals.push_back(std::bit_cast<B>(static_cast<bits_t>(e)));
    }

    const auto mx {std::numeric_limits<B>::max()};
    const auto half_ulp_max {std::ldexp(B{1}, std::numeric_limits<B>::max_exponent - std::numeric_limits<B>::digits - 1)};
    const B extra[] {
        half_ulp_max, std::nextafter(half_ulp_max, B{0}), std::nextafter(half_ulp_max, mx), -half_ulp_max,
        std::sqrt(mx), std::nextafter(std::sqrt(mx), mx), std::nextafter(std::sqrt(mx), B{0}), -std::sqrt(mx),
        mx / B{2}, std::nextafter(mx / B{2}, mx), mx / B{3}, B{3}, B{0.1}, B{-0.1}, B{1.5}, B{-2},
        std::numeric_limits<B>::min() * B{2}, std::numeric_limits<B>::denorm_min() * B{3},
        std::ldexp(B{1}, std::numeric_limits<B>::min_exponent / 2), std::ldexp(B{1}, std::numeric_limits<B>::max_exponent / 2),
        std::ldexp(B{1.75}, std::numeric_limits<B>::max_exponent / 2 - 1), B{1} / mx,
    };
    for (const auto x : extra)
    {
        vals.push_back(x);
    }

    std::vector<pair_t> pool {};
    for (const auto x : vals)
    {
        for (const auto y : vals)
        {
            pool.emplace_back(x, y);
        }
    }

    drv::rng r {0xF10A7ULL + sizeof(B)};
    const auto rnd {[&r]() -> B
    {
        const auto sel {r.next() % 100U};
        const auto frac {static_cast<B>(1) + static_cast<B>(r.next() >> 11) / static_cast<B>(9007199254740992.0)};
        const auto sign {(r.next() & 1U) != 0U ? B{-1} : B{1}};
        if (sel < 25U)
        {
            return std::bit_cast<B>(static_cast<bits_t>(r.next()));
        }
        if (sel < 65U)
        {
            return sign * std::ldexp(frac, static_cast<int>(r.next() % 41U) - 20);
        }
        if (sel < 85U)
        {
            return sign * std::ldexp(frac, std::numeric_limits<B>::max_exponent - 1 - static_cast<int>(r.next() % 4U));
        }
        return sign * std::ldexp(frac, std::numeric_limits<B>::min_exponent - static_cast<int>(r.next() % 30U));
    }};

    for (int i {}; i < 60000; ++i)
    {
        pool.emplace_back(rnd(), rnd());
    }

    for (std::size_t i {pool.size()}; i > 1U; --i)
    {
        std::swap(pool[i - 1U], pool[r.next() % i]);
    }

    return pool;
}

template <int N>
using input_t = std::pair<std::array<B, static_cast<std::size_t>(N)>, std::array<B, static_cast<std::size_t>(N)>>;

template <int N>
auto make_inputs(const std::vector<pair_t>& pool) -> std::vector<input_t<N>>
{
    std::vector<input_t<N>> in {};
    drv::rng r {0xBEEFULL + static_cast<std::uint64_t>(N)};
    constexpr auto n {static_cast<std::size_t>(N)};

    for (std::size_t k {}; k + n <= std::min<std::size_t>(pool.size(), 40000U); k += n)
    {
        input_t<N> x {};
        for (std::size_t i {}; i < n; ++i)
        {
            x.first[i] = pool[k + i].first;
            x.second[i] = pool[k + i].second;
        }
        in.push_back(x);
    }

    for (std::size_t k {}; k < 8000U; ++k)
    {
        input_t<N> x {};
        x.first.fill(B{1});
        x.second.fill(B{1});
        const auto& p {pool[r.next() % pool.size()]};
        const auto lane {r.next() % n};
        x.first[lane] = p.first;
        x.second[lane] = p.second;
        in.push_back(x);
    }

    for (std::size_t k {}; k < 4000U; ++k)
    {
        input_t<N> x {};
        for (std::size_t i {}; i < n; ++i)
        {
            x.first[i] = static_cast<B>(1U + r.next() % 3U);
            x.second[i] = static_cast<B>(1U + r.next() % 3U);
        }
        for (int t {}; t < 2; ++t)
        {
            const auto& p {pool[r.next() % pool.size()]};
            const auto lane {r.next() % n};
            x.first[lane] = p.first;
            x.second[lane] = p.second;
        }
        in.push_back(x);
    }

    return in;
}

template <class T, class Other, int N>
void type_ops(const char* tn, const std::vector<input_t<N>>& in)
{
    using drv::check2;
    using drv::check_whole;
    using arr_t = std::array<T, static_cast<std::size_t>(N)>;

    // Computed NaNs: payloads are not compared
    drv::g_canon_nan = true;
    check2<T, N>("a + b", tn, in, L2(a + b));
    check2<T, N>("a - b", tn, in, L2(a - b));
    check2<T, N>("a * b", tn, in, L2(a * b));
    check2<T, N>("a / b", tn, in, L2(a / b));
    check2<T, N>("overflowing_add", tn, in, L2(overflowing_add(a, b)));
    check2<T, N>("overflowing_sub", tn, in, L2(overflowing_sub(a, b)));
    check2<T, N>("overflowing_mul", tn, in, L2(overflowing_mul(a, b)));
    check2<T, N>("overflowing_div", tn, in, L2(overflowing_div(a, b)));

    check_whole<T, N>("reduce +", tn, in, L2((static_cast<void>(b), simd::reduce(a))),
                      [](drv::outcome& o, const arr_t& a, const arr_t&)
                      {
                          auto res {a[0]};
                          for (std::size_t i {1}; i < a.size(); ++i)
                          {
                              res = res + a[i];
                          }
                          drv::absorb(o, res);
                      });
    check_whole<T, N>("reduce *", tn, in, L2((static_cast<void>(b), simd::reduce(a, std::multiplies<>{}))),
                      [](drv::outcome& o, const arr_t& a, const arr_t&)
                      {
                          auto res {a[0]};
                          for (std::size_t i {1}; i < a.size(); ++i)
                          {
                              res = res * a[i];
                          }
                          drv::absorb(o, res);
                      });
    check_whole<T, N>("reduce (x - y) on a * b", tn, in,
                      [](const auto& a, const auto& b) { return simd::reduce(simd::select(a < b, a, b), [](const T x, const T y) { return x - y; }); },
                      [](drv::outcome& o, const arr_t& a, const arr_t& b)
                      {
                          auto res {a[0] < b[0] ? a[0] : b[0]};
                          for (std::size_t i {1}; i < a.size(); ++i)
                          {
                              res = res - (a[i] < b[i] ? a[i] : b[i]);
                          }
                          drv::absorb(o, res);
                      });

    // Selection: bit for bit, payloads included
    drv::g_canon_nan = false;
    check2<T, N>("a == b", tn, in, L2(a == b));
    check2<T, N>("a != b", tn, in, L2(a != b));
    check2<T, N>("a < b", tn, in, L2(a < b));
    check2<T, N>("a <= b", tn, in, L2(a <= b));
    check2<T, N>("a > b", tn, in, L2(a > b));
    check2<T, N>("a >= b", tn, in, L2(a >= b));
    check2<T, N>("min", tn, in, L2(simd::min(a, b)), L2(std::min(a, b)));
    check2<T, N>("max", tn, in, L2(simd::max(a, b)), L2(std::max(a, b)));
    check2<T, N>("min(b,a)", tn, in, L2(simd::min(b, a)), L2(std::min(b, a)));
    check2<T, N>("max(b,a)", tn, in, L2(simd::max(b, a)), L2(std::max(b, a)));
    check2<T, N>("select(a<b,a,b)", tn, in, L2(simd::select(a < b, a, b)), L2(a < b ? a : b));
    check2<T, N>("select(a==b,b,a)", tn, in, L2(simd::select(a == b, b, a)), L2(a == b ? b : a));
    check2<T, N>("select(a!=a,b,a)", tn, in, L2(simd::select(a != a, b, a)), L2(a != a ? b : a));
    check2<T, N>("clamp(a,-1,b>=-1?b:-1)", tn, in,
                 [](const auto& a, const auto& b)
                 {
                     using V = std::remove_cvref_t<decltype(a)>;
                     const V k {T{B{-1}}};
                     return simd::clamp(a, k, simd::select(b >= k, b, k));
                 },
                 [](const auto& a, const auto& b)
                 {
                     const T k {B{-1}};
                     return std::clamp(a, k, b >= k ? b : k);
                 });
    check2<T, N>("clamp(a,b,b)", tn, in, L2(simd::clamp(a, b, b)), L2(std::clamp(a, b, b)));
    check2<T, N>("clamp(a,-0,+0)", tn, in,
                 [](const auto& a, const auto&)
                 {
                     using V = std::remove_cvref_t<decltype(a)>;
                     return simd::clamp(a, V{T{B{-0.0}}}, V{T{B{0.0}}});
                 },
                 [](const auto& a, const auto&) { return std::clamp(a, T{B{-0.0}}, T{B{0.0}}); });

    check_whole<T, N>("convert policy", tn, in,
                      [](const auto& a, const auto&) { return simd::vec<Other, N>{a}; },
                      [](drv::outcome& o, const arr_t& a, const arr_t&)
                      {
                          for (const auto x : a)
                          {
                              drv::absorb(o, Other{static_cast<B>(x)});
                          }
                      });

    // reduce_min and reduce_max: no NaN lane; a zero result is compared by value
    {
        std::vector<input_t<N>> clean {};
        for (const auto& x : in)
        {
            auto ok {true};
            for (const auto v : x.first)
            {
                ok = ok && !(v != v);
            }
            if (ok)
            {
                clean.push_back(x);
            }
        }

        const auto zero_fold {[](drv::outcome& o)
        {
            if (!o.lanes.empty() && (o.lanes[0] << (65U - sizeof(B) * 8U)) == 0U)
            {
                o.lanes[0] = 0U;
            }
        }};
        static_cast<void>(zero_fold);

        check_whole<T, N>("reduce_min", tn, clean,
                          [](const auto& a, const auto&)
                          {
                              const auto r {simd::reduce_min(a)};
                              return static_cast<B>(r) == B{0} ? T{B{0}} : r;
                          },
                          [](drv::outcome& o, const arr_t& a, const arr_t&)
                          {
                              auto res {a[0]};
                              for (std::size_t i {1}; i < a.size(); ++i)
                              {
                                  res = std::min(res, a[i]);
                              }
                              drv::absorb(o, static_cast<B>(res) == B{0} ? T{B{0}} : res);
                          });
        check_whole<T, N>("reduce_max", tn, clean,
                          [](const auto& a, const auto&)
                          {
                              const auto r {simd::reduce_max(a)};
                              return static_cast<B>(r) == B{0} ? T{B{0}} : r;
                          },
                          [](drv::outcome& o, const arr_t& a, const arr_t&)
                          {
                              auto res {a[0]};
                              for (std::size_t i {1}; i < a.size(); ++i)
                              {
                                  res = std::max(res, a[i]);
                              }
                              drv::absorb(o, static_cast<B>(res) == B{0} ? T{B{0}} : res);
                          });
    }
}

template <int N>
void run_n(const std::vector<pair_t>& pool)
{
    const auto in {make_inputs<N>(pool)};

    type_ops<T_throw, T_sat, N>("throw", in);
    type_ops<T_sat, T_hand, N>("sat", in);
    type_ops<T_hand, T_throw, N>("handler", in);

    std::printf("done N=%d inputs=%zu cases=%ld mismatches=%ld\n", N, in.size(), drv::g_cases, drv::g_mismatches);
    std::fflush(stdout);
}

int main()
{
    const auto pool {make_pool()};
    std::printf("basis bytes=%zu pool=%zu\n", sizeof(B), pool.size());

#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::printf("backend: std::simd, native lanes=%d\n", static_cast<int>(simd::vec<T_throw>::size()));
#else
    std::printf("backend: array\n");
#endif

#ifdef NONE
    run_n<NONE>(pool);
#else
    run_n<static_cast<int>(16U / sizeof(B))>(pool);
    run_n<1>(pool);
    run_n<3>(pool);
    run_n<5>(pool);
    run_n<7>(pool);
    run_n<static_cast<int>(2U * (16U / sizeof(B)) + 3U)>(pool);
#endif

    std::printf("TOTAL cases=%ld mismatches=%ld\n", drv::g_cases, drv::g_mismatches);
    return drv::g_mismatches == 0 ? 0 : 1;
}
