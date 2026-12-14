// L09-F1 H6: SIMD shift lanes against the scalar shift functions (array backend on this host).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <array>
#include <cstdio>
#include <random>
#include <stdexcept>
#include <vector>

using namespace boost::safe_numbers;

long g_cases {};
long g_bad {};

template <class T, class ST, class HT>
void run(const char* name, std::mt19937_64& rng)
{
    using B = typename T::basis_type;
    constexpr int n {std::numeric_limits<B>::digits};
    constexpr int N {4};
    std::vector<B> lhs {B {0}, std::numeric_limits<B>::max()};
    for (int k {0}; k < n; ++k)
    {
        lhs.push_back(static_cast<B>(B {1} << k));
        lhs.push_back(static_cast<B>((B {1} << k) - 1U));
        lhs.push_back(static_cast<B>((B {1} << k) + 1U));
    }
    std::vector<B> rhs {};
    for (int k {0}; k <= n + 2; ++k)
    {
        rhs.push_back(static_cast<B>(k));
    }
    for (int k {0}; k < n; ++k)
    {
        rhs.push_back(static_cast<B>(B {1} << k));
        rhs.push_back(static_cast<B>((B {1} << k) + 1U));
        rhs.push_back(static_cast<B>(std::numeric_limits<B>::max() - static_cast<B>(k)));
    }
    const auto pick = [&](const std::vector<B>& v) { return v[rng() % v.size()]; };

    for (int iter {0}; iter < 200000; ++iter)
    {
        std::array<B, N> la {};
        std::array<B, N> ra {};
        // mostly valid lanes so the hot path and the replay path are both taken
        const bool mostly_valid {(iter % 3) != 0};
        for (int i {0}; i < N; ++i)
        {
            la[static_cast<std::size_t>(i)] = pick(lhs);
            ra[static_cast<std::size_t>(i)] = mostly_valid && (rng() % 8 != 0) ? B {0} : pick(rhs);
            if (mostly_valid && ra[static_cast<std::size_t>(i)] == 0 && (la[static_cast<std::size_t>(i)] >> (n - 1)) != 0)
            {
                la[static_cast<std::size_t>(i)] = static_cast<B>(la[static_cast<std::size_t>(i)] >> 1);
            }
        }
        la = sn::opaque(la);
        ra = sn::opaque(ra);
        const simd::vec<T, N> a {la};
        const simd::vec<T, N> b {ra};
        const simd::vec<ST, N> sa {la};
        const simd::vec<ST, N> sb {ra};
        const simd::vec<HT, N> ha {la};
        const simd::vec<HT, N> hb {ra};

        const auto ol {overflowing_shl(a, b)};
        const auto orr {overflowing_shr(a, b)};
        const auto sl {saturating_shl(a, b)};
        const auto sr {saturating_shr(a, b)};
        const auto cl {checked_shl(a, b)};
        const auto cr {checked_shr(a, b)};
        const auto sol {sa << sb};
        const auto sor {sa >> sb};
        sn::reset_record();
        const auto hl {ha << hb};
        const int hl_calls {sn::record().calls};
        sn::reset_record();
        const auto hr {ha >> hb};
        const int hr_calls {sn::record().calls};

        bool any_l {false};
        bool any_r {false};
        int nl {0};
        int nr {0};
        bool bad {false};
        for (int i {0}; i < N; ++i)
        {
            const T x {la[static_cast<std::size_t>(i)]};
            const T y {ra[static_cast<std::size_t>(i)]};
            const HT hx {la[static_cast<std::size_t>(i)]};
            const HT hy {ra[static_cast<std::size_t>(i)]};
            const auto e1 {overflowing_shl(x, y)};
            const auto e2 {overflowing_shr(x, y)};
            any_l = any_l || e1.second;
            any_r = any_r || e2.second;
            nl += e1.second ? 1 : 0;
            nr += e2.second ? 1 : 0;
            bad = bad || ol.first[i] != e1.first || ol.second[i] != e1.second;
            bad = bad || orr.first[i] != e2.first || orr.second[i] != e2.second;
            bad = bad || sl[i] != saturating_shl(x, y) || sr[i] != saturating_shr(x, y);
            bad = bad || static_cast<B>(sol[i]) != static_cast<B>(saturating_shl(x, y)) || static_cast<B>(sor[i]) != static_cast<B>(saturating_shr(x, y));
            bad = bad || hl[i] != (hx << hy) || hr[i] != (hx >> hy);
            if (cl.has_value())
            {
                bad = bad || (*cl)[i] != e1.first;
            }
            if (cr.has_value())
            {
                bad = bad || (*cr)[i] != e2.first;
            }
        }
        bad = bad || cl.has_value() == any_l || cr.has_value() == any_r || hl_calls != nl || hr_calls != nr;

        // throwing operators
        bool threw_l {false};
        bool threw_r {false};
        try
        {
            const auto t {a << b};
            for (int i {0}; i < N; ++i)
            {
                bad = bad || (!any_l && t[i] != ol.first[i]);
            }
        }
        catch (const std::overflow_error&)
        {
            threw_l = true;
        }
        try
        {
            const auto t {a >> b};
            for (int i {0}; i < N; ++i)
            {
                bad = bad || (!any_r && t[i] != orr.first[i]);
            }
        }
        catch (const std::overflow_error&)
        {
            threw_r = true;
        }
        bad = bad || threw_l != any_l || threw_r != any_r;

        g_cases += 14;
        if (bad)
        {
            ++g_bad;
            if (g_bad <= 20)
            {
                std::printf("VIOLATION: %s simd shift mismatch, lanes lhs {%llu, %llu, %llu, %llu} rhs {%llu, %llu, %llu, %llu} (any_l %d threw_l %d any_r %d threw_r %d hl_calls %d nl %d)\n",
                            name, static_cast<unsigned long long>(la[0]), static_cast<unsigned long long>(la[1]),
                            static_cast<unsigned long long>(la[2]), static_cast<unsigned long long>(la[3]),
                            static_cast<unsigned long long>(ra[0]), static_cast<unsigned long long>(ra[1]),
                            static_cast<unsigned long long>(ra[2]), static_cast<unsigned long long>(ra[3]), any_l, threw_l, any_r, threw_r,
                            hl_calls, nl);
            }
        }
    }
    std::printf("%s done\n", name);
}

int main()
{
    std::mt19937_64 rng {20261212U};
    using rh = sn::recording_handler;
    run<u8, sat_u8, basic_u8<rh>>("u8", rng);
    run<u16, sat_u16, basic_u16<rh>>("u16", rng);
    run<u32, sat_u32, basic_u32<rh>>("u32", rng);
    run<u64, sat_u64, basic_u64<rh>>("u64", rng);
    std::printf("checks %ld, violations %ld\n", g_cases, g_bad);
    return g_bad == 0 ? 0 : 1;
}
