// Constant-evaluation vs runtime differential kit (PLAN 2.4; lane L04).
//
// An Op is a type with `static constexpr auto apply(T a, T b)` returning T, std::pair<T, bool>
// or std::optional<T> (any policy form, recording-handler types included). For each input pair
// the kit evaluates Op::apply
//   * in constant evaluation: a constexpr variable when SN-probe says the call is a constant
//     expression, else "error" (a throw or exit during constant evaluation is a compile-time error);
//   * at runtime: on operands passed through sn::opaque(), "error" when it throws.
// and prints every disagreement as "VIOLATION: ..." (value, flag, engaged state, or error).
//
//   struct mul_op { template <class T> static constexpr auto apply(T a, T b) { return a * b; } };
//   static constexpr auto in {sn::ce::cross<std::uint32_t, 20>()};
//   int bad {sn::ce::compare<u32, mul_op, in>("u32 *")};
//
// Inputs are a constexpr std::array of {a, b} builtin pairs; cross<B, K>() crosses the first K
// edge values of B (0, +-1, +-2, MAX, MAX-1, MIN, MIN+1, powers of two, ...). Strict types are out
// of scope (exit, not throw). Each pair is one template instantiation: keep batches to a few hundred.

#ifndef SN_HARNESS_CONSTEXPR_KIT_HPP
#define SN_HARNESS_CONSTEXPR_KIT_HPP

#include "oracle/constexpr_probe.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <type_traits>
#include <utility>

namespace sn::ce
{

// A result in a form both contexts can produce and compare: error, or value bits plus flag.
struct enc
{
    bool error {false};
    bool flag {false}; // pair: the overflow flag; optional: engaged
    std::uint64_t lo {0};
    std::uint64_t hi {0};

    constexpr bool operator==(const enc&) const = default;
};

template <class V>
constexpr void put_bits(enc& e, const V& v)
{
    using B = typename V::basis_type;
    const auto b {static_cast<B>(v)};
    if constexpr (std::is_integral_v<B>)
    {
        e.lo = static_cast<std::uint64_t>(b);
        e.hi = (std::is_signed_v<B> && b < 0) ? ~std::uint64_t {0} : 0;
    }
    else
    {
        e.lo = static_cast<std::uint64_t>(b.low);
        e.hi = static_cast<std::uint64_t>(b.high);
    }
}

template <class R>
constexpr enc encode(const R& r)
{
    enc e {};
    if constexpr (requires {
                      r.second;
                      r.first;
                  })
    {
        put_bits(e, r.first);
        e.flag = r.second;
    }
    else if constexpr (requires { r.has_value(); })
    {
        e.flag = r.has_value();
        if (r.has_value())
        {
            put_bits(e, *r);
        }
    }
    else
    {
        put_bits(e, r);
    }
    return e;
}

template <class B>
struct pair_in
{
    B a;
    B b;
};

// All pairs of the first K edge values of B.
template <class B, std::size_t K>
constexpr auto cross()
{
    constexpr auto e {sn::edges::int_edges<B>()};
    static_assert(K <= e.n, "K exceeds the edge set");
    std::array<pair_in<B>, K * K> out {};
    for (std::size_t i {0}; i < K; ++i)
    {
        for (std::size_t j {0}; j < K; ++j)
        {
            out[i * K + j] = pair_in<B> {e.v[i], e.v[j]};
        }
    }
    return out;
}

// Constant side for input I: the encoded result, or error when it is not a constant expression.
template <class T, class Op, const auto& In, std::size_t I>
constexpr enc constant_side()
{
    using B = typename T::basis_type;
    if constexpr (sn::constant_evaluable<
                      [] { return Op::apply(T {static_cast<B>(In[I].a)}, T {static_cast<B>(In[I].b)}); }>)
    {
        constexpr enc e {encode(Op::apply(T {static_cast<B>(In[I].a)}, T {static_cast<B>(In[I].b)}))};
        return e;
    }
    else
    {
        return enc {true};
    }
}

template <class T, class Op>
enc runtime_side(const T a, const T b)
{
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
    try
    {
        return encode(Op::apply(sn::opaque(a), sn::opaque(b)));
    }
    catch (...)
    {
        return enc {true};
    }
#else
    return encode(Op::apply(sn::opaque(a), sn::opaque(b)));
#endif
}

inline void describe(char* buf, const std::size_t n, const enc& e)
{
    if (e.error)
    {
        std::snprintf(buf, n, "error");
    }
    else
    {
        std::snprintf(buf, n, "value 0x%llx:%016llx flag %d", static_cast<unsigned long long>(e.hi),
                      static_cast<unsigned long long>(e.lo), e.flag ? 1 : 0);
    }
}

template <class T, class Op, const auto& In, std::size_t... I>
int compare_impl(const char* name, std::index_sequence<I...>)
{
    using B = typename T::basis_type;
    constexpr std::array<enc, sizeof...(I)> ct {constant_side<T, Op, In, I>()...};
    auto bad {0};
    for (std::size_t i {0}; i < sizeof...(I); ++i)
    {
        const auto rt {runtime_side<T, Op>(T {static_cast<B>(In[i].a)}, T {static_cast<B>(In[i].b)})};
        if (!(rt == ct[i]))
        {
            char c[96];
            char r[96];
            describe(c, sizeof(c), ct[i]);
            describe(r, sizeof(r), rt);
            std::printf("VIOLATION: %s a=%lld b=%lld: constant evaluation gives %s, runtime gives %s\n", name,
                        static_cast<long long>(In[i].a), static_cast<long long>(In[i].b), c, r);
            ++bad;
        }
    }
    std::printf("%s: %zu inputs, %d disagreement(s)\n", name, sizeof...(I), bad);
    return bad;
}

// Returns the number of disagreements between constant evaluation and runtime over In.
template <class T, class Op, const auto& In>
int compare(const char* name)
{
    return compare_impl<T, Op, In>(name, std::make_index_sequence<std::size(In)> {});
}

} // namespace sn::ce

#endif // SN_HARNESS_CONSTEXPR_KIT_HPP
