// H3: cmath classification and comparison predicates, constant evaluation vs runtime vs std::.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include "oracle/edge_values.hpp"
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

template <typename F>
struct info
{
    using basis = typename F::basis_type;
    using bits = std::conditional_t<sizeof(basis) == 4, std::uint32_t, std::uint64_t>;
};

template <typename F>
constexpr auto mk(const typename info<F>::bits b) -> F
{
    return F {std::bit_cast<typename info<F>::basis>(b)};
}

// 12 predicate bits per pair
template <typename F>
constexpr auto lib_preds(const F x, const F y) -> std::uint32_t
{
    std::uint32_t r {};
    r |= isnan(x) ? 1U : 0U;
    r |= isinf(x) ? 2U : 0U;
    r |= isfinite(x) ? 4U : 0U;
    r |= isnormal(x) ? 8U : 0U;
    r |= signbit(x) ? 16U : 0U;
    r |= isunordered(x, y) ? 32U : 0U;
    r |= isgreater(x, y) ? 64U : 0U;
    r |= isgreaterequal(x, y) ? 128U : 0U;
    r |= isless(x, y) ? 256U : 0U;
    r |= islessequal(x, y) ? 512U : 0U;
    r |= islessgreater(x, y) ? 1024U : 0U;
    r |= static_cast<std::uint32_t>(fpclassify(x) == FP_NAN ? 1 : fpclassify(x) == FP_INFINITE ? 2 : fpclassify(x) == FP_ZERO ? 3 : fpclassify(x) == FP_SUBNORMAL ? 4 : fpclassify(x) == FP_NORMAL ? 5 : 6) << 12;
    return r;
}

template <typename B>
auto std_preds(const B x, const B y) -> std::uint32_t
{
    std::uint32_t r {};
    r |= std::isnan(x) ? 1U : 0U;
    r |= std::isinf(x) ? 2U : 0U;
    r |= std::isfinite(x) ? 4U : 0U;
    r |= std::isnormal(x) ? 8U : 0U;
    r |= std::signbit(x) ? 16U : 0U;
    r |= std::isunordered(x, y) ? 32U : 0U;
    r |= std::isgreater(x, y) ? 64U : 0U;
    r |= std::isgreaterequal(x, y) ? 128U : 0U;
    r |= std::isless(x, y) ? 256U : 0U;
    r |= std::islessequal(x, y) ? 512U : 0U;
    r |= std::islessgreater(x, y) ? 1024U : 0U;
    const int c {std::fpclassify(x)};
    r |= static_cast<std::uint32_t>(c == FP_NAN ? 1 : c == FP_INFINITE ? 2 : c == FP_ZERO ? 3 : c == FP_SUBNORMAL ? 4 : c == FP_NORMAL ? 5 : 6) << 12;
    return r;
}

template <typename F>
int run(const char* name)
{
    using basis = typename info<F>::basis;
    static constexpr auto& e {sn::edges::float_edges<basis>};
    static constexpr std::size_t n {std::size(e)};
    static constexpr auto tab {[]
    {
        std::array<std::uint32_t, n * n> t {};
        for (std::size_t i {}; i < n; ++i)
        {
            for (std::size_t j {}; j < n; ++j)
            {
                t[i * n + j] = lib_preds(mk<F>(e[i]), mk<F>(e[j]));
            }
        }
        return t;
    }()};

    int bad {};
    for (std::size_t i {}; i < n; ++i)
    {
        for (std::size_t j {}; j < n; ++j)
        {
            const auto bx {sn::opaque(e[i])};
            const auto by {sn::opaque(e[j])};
            const auto rt {lib_preds(mk<F>(bx), mk<F>(by))};
            const auto st {std_preds(std::bit_cast<basis>(bx), std::bit_cast<basis>(by))};
            if (tab[i * n + j] != rt || rt != st)
            {
                if (++bad <= 5)
                {
                    std::printf("MISMATCH %s x=%llx y=%llx constant %x runtime %x std %x\n", name,
                                static_cast<unsigned long long>(bx), static_cast<unsigned long long>(by), tab[i * n + j], rt, st);
                }
            }
        }
    }
    std::printf("%s: %zu pairs, %d mismatches\n", name, n * n, bad);
    return bad;
}

int main()
{
    int bad {};
    bad += run<f32>("f32");
    bad += run<f64>("f64");
    bad += run<sat_f32>("sat_f32");
    bad += run<sat_f64>("sat_f64");
    return bad != 0 ? 1 : 0;
}
