// H14: cmath wrappers in newer standard modes (libc++ makes some std:: functions constexpr in
// C++23): which wrappers are constant, and where they are, does the constant outcome (value or
// error) match the runtime call on the same input?
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include "oracle/edge_values.hpp"
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;

template <typename F>
struct info
{
    using basis = typename F::basis_type;
    using bits = std::conditional_t<sizeof(basis) == 4, std::uint32_t, std::uint64_t>;
};

template <typename F, std::size_t I>
constexpr auto edge() -> F
{
    return F {std::bit_cast<typename info<F>::basis>(static_cast<typename info<F>::bits>(sn::edges::float_edges<typename info<F>::basis>[I]))};
}

constexpr std::size_t NE {29};

#define UNARY_LIST(X) X(sin) X(cos) X(tan) X(asin) X(acos) X(atan) X(sinh) X(cosh) X(tanh) X(asinh) X(acosh) X(atanh) \
    X(exp) X(exp2) X(expm1) X(log) X(log2) X(log10) X(log1p) X(logb) X(sqrt) X(cbrt) X(erf) X(erfc) X(tgamma) X(lgamma) \
    X(floor) X(ceil) X(trunc) X(round) X(nearbyint) X(rint) X(abs) X(fabs)
#define BINARY_LIST(X) X(atan2) X(pow) X(hypot) X(fmod) X(remainder) X(fdim) X(fmin) X(fmax) X(copysign) X(nextafter)

#define X(fn) struct u_##fn { static constexpr const char* name {#fn}; template <typename F> static constexpr auto call(const F x) { return fn(x); } };
UNARY_LIST(X)
#undef X
#define X(fn) struct b_##fn { static constexpr const char* name {#fn}; template <typename F> static constexpr auto call(const F x, const F y) { return fn(x, y); } };
BINARY_LIST(X)
#undef X

template <typename Op, typename F, std::size_t I>
concept u_ce = requires { typename std::integral_constant<int, ((void)Op::call(edge<F, I>()), 0)>; };
template <typename Op, typename F, std::size_t I, std::size_t J>
concept b_ce = requires { typename std::integral_constant<int, ((void)Op::call(edge<F, I>(), edge<F, J>()), 0)>; };

static long n_cases {};
static long n_const {};
static long n_bad_outcome {};
static long n_bad_value {};
static long n_spurious {};

template <typename F>
struct rt_res
{
    int code {}; // 0 value, 1 overflow, 2 underflow, 3 domain, 4 other
    typename info<F>::bits bits {};
};

template <typename F, typename Fn>
auto guarded(Fn fn) -> rt_res<F>
{
    using B = typename info<F>::basis;
    try
    {
        return rt_res<F> {0, std::bit_cast<typename info<F>::bits>(static_cast<B>(fn()))};
    }
    catch (const std::overflow_error&) { return rt_res<F> {1, 0}; }
    catch (const std::underflow_error&) { return rt_res<F> {2, 0}; }
    catch (const std::domain_error&) { return rt_res<F> {3, 0}; }
    catch (...) { return rt_res<F> {4, 0}; }
}

template <typename F>
void judge(const char* fname, const char* tname, const unsigned long long xa, const unsigned long long xb, const bool is_ce, const bool has_cv, const typename info<F>::bits cv, const rt_res<F>& rt)
{
    ++n_cases;
    if (is_ce)
    {
        ++n_const;
    }
    if (is_ce && rt.code != 0)
    {
        ++n_bad_outcome;
        std::printf("OUTCOME %s %s(%llx, %llx): constant expression, runtime throws (code %d)\n", tname, fname, xa, xb, rt.code);
    }
    else if (is_ce && has_cv && cv != rt.bits)
    {
        ++n_bad_value;
        if (n_bad_value <= 40)
        {
            std::printf("VALUE   %s %s(%llx, %llx): constant %llx, runtime %llx\n", tname, fname, xa, xb, static_cast<unsigned long long>(cv), static_cast<unsigned long long>(rt.bits));
        }
    }
}

template <typename Op, typename F, std::size_t I>
void u_one(const char* tname)
{
    using B = typename info<F>::basis;
    constexpr bool is_ce {u_ce<Op, F, I>};
    typename info<F>::bits cv {};
    if constexpr (is_ce)
    {
        constexpr auto c {Op::call(edge<F, I>())};
        cv = std::bit_cast<typename info<F>::bits>(static_cast<B>(c));
    }
    const auto x {sn::opaque(edge<F, I>())};
    const auto rt {guarded<F>([&] { return Op::call(x); })};
    judge<F>(Op::name, tname, static_cast<unsigned long long>(sn::edges::float_edges<B>[I]), 0ULL, is_ce, true, cv, rt);
}

template <typename Op, typename F, std::size_t I, std::size_t J>
void b_one(const char* tname)
{
    using B = typename info<F>::basis;
    constexpr bool is_ce {b_ce<Op, F, I, J>};
    typename info<F>::bits cv {};
    if constexpr (is_ce)
    {
        constexpr auto c {Op::call(edge<F, I>(), edge<F, J>())};
        cv = std::bit_cast<typename info<F>::bits>(static_cast<B>(c));
    }
    const auto x {sn::opaque(edge<F, I>())};
    const auto y {sn::opaque(edge<F, J>())};
    const auto rt {guarded<F>([&] { return Op::call(x, y); })};
    judge<F>(Op::name, tname, static_cast<unsigned long long>(sn::edges::float_edges<B>[I]), static_cast<unsigned long long>(sn::edges::float_edges<B>[J]), is_ce, true, cv, rt);
}

template <typename Op, typename F>
void u_all(const char* tname)
{
    const long before {n_const};
    [&]<std::size_t... I>(std::index_sequence<I...>) { (u_one<Op, F, I>(tname), ...); }(std::make_index_sequence<NE> {});
    std::printf("  %-10s %s: constant on %ld of %zu inputs\n", Op::name, tname, n_const - before, NE);
}

// Binary: a 13-value subset of the edges on each side
constexpr std::array<std::size_t, 13> pick {0, 1, 2, 4, 6, 8, 10, 12, 14, 17, 20, 24, 28};

template <typename Op, typename F, std::size_t I>
void b_row(const char* tname)
{
    [&]<std::size_t... J>(std::index_sequence<J...>) { (b_one<Op, F, pick[I], pick[J]>(tname), ...); }(std::make_index_sequence<13> {});
}

template <typename Op, typename F>
void b_all(const char* tname)
{
    const long before {n_const};
    [&]<std::size_t... I>(std::index_sequence<I...>) { (b_row<Op, F, I>(tname), ...); }(std::make_index_sequence<13> {});
    std::printf("  %-10s %s: constant on %ld of 169 inputs\n", Op::name, tname, n_const - before);
}

int main()
{
    #define X(fn) u_all<u_##fn, f32>("f32"); u_all<u_##fn, f64>("f64");
    UNARY_LIST(X)
    #undef X
    #define X(fn) b_all<b_##fn, f32>("f32"); b_all<b_##fn, f64>("f64");
    BINARY_LIST(X)
    #undef X
    std::printf("cases %ld, constant %ld, constant but runtime throws %ld, value differs %ld\n", n_cases, n_const, n_bad_outcome, n_bad_value);
    return n_bad_outcome != 0 ? 1 : 0;
}
