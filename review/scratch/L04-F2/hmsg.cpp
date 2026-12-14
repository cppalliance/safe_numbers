// H6: the message a user handler receives, in constant evaluation and at runtime, against the
// what() of the throwing type for the same failure (C.HANDLER.KIND.1).
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

using namespace boost::safe_numbers;

// Returns character K of the message (0 past its end), and 100 + kind for K == -1
template <int K>
struct ch
{
    template <typename U>
    constexpr auto on_error(const error_kind kind, const U, const char* const m) const noexcept -> U
    {
        if (K < 0)
        {
            return static_cast<U>(100 + static_cast<int>(kind));
        }
        int i {};
        while (i < K && m[i] != '\0')
        {
            ++i;
        }
        return static_cast<U>(static_cast<int>(m[i]));
    }
};

constexpr int NCH {96};
using text = std::array<char, NCH + 1>;

template <typename C, typename H>
concept ce_ok = requires { typename std::integral_constant<int, ((void)C::template run<H>(false), 0)>; };

// Message seen in constant evaluation ("" with ok = false when the call is not constant)
template <typename C>
struct ce_msg
{
    template <int K>
    static constexpr auto one() -> int
    {
        if constexpr (ce_ok<C, ch<K>>)
        {
            constexpr int r {C::template run<ch<K>>(false)};
            return r;
        }
        else
        {
            return -1;
        }
    }

    static constexpr auto get() -> std::pair<text, bool>
    {
        return []<std::size_t... I>(std::index_sequence<I...>)
        {
            const std::array<int, NCH> codes {one<static_cast<int>(I)>()...};
            text t {};
            bool ok {true};
            for (std::size_t i {}; i < NCH; ++i)
            {
                if (codes[i] < 0)
                {
                    ok = false;
                }
                else
                {
                    t[i] = static_cast<char>(codes[i]);
                }
            }
            return std::pair<text, bool> {t, ok};
        }(std::make_index_sequence<NCH> {});
    }

    static constexpr auto kind() -> int
    {
        if constexpr (ce_ok<C, ch<-1>>)
        {
            constexpr int r {C::template run<ch<-1>>(false)};
            return r;
        }
        else
        {
            return -1;
        }
    }
};

template <typename C>
auto rt_msg() -> text
{
    return []<std::size_t... I>(std::index_sequence<I...>)
    {
        const std::array<int, NCH> codes {C::template run<ch<static_cast<int>(I)>>(true)...};
        text t {};
        for (std::size_t i {}; i < NCH; ++i)
        {
            t[i] = static_cast<char>(codes[i]);
        }
        return t;
    }(std::make_index_sequence<NCH> {});
}

static int n_cases {};
static int n_bad {};
static int n_nc {};

template <typename C>
void check(const char* label)
{
    static constexpr auto ce {ce_msg<C>::get()};
    static constexpr int ce_kind {ce_msg<C>::kind()};
    const auto rt {rt_msg<C>()};
    const int rt_kind {C::template run<ch<-1>>(true)};
    std::string thrown {"<no exception>"};
    try
    {
        C::throwing();
    }
    catch (const std::exception& e)
    {
        thrown = e.what();
    }
    ++n_cases;
    const bool rt_ok {thrown == rt.data()};
    const bool ce_same {!ce.second || (std::strcmp(ce.first.data(), rt.data()) == 0 && ce_kind == rt_kind)};
    if (!ce.second)
    {
        ++n_nc;
    }
    if (!rt_ok || !ce_same)
    {
        ++n_bad;
        std::printf("MISMATCH %-28s constant [%d] \"%s\" | runtime [%d] \"%s\" | throwing type \"%s\"\n",
                    label, ce_kind, ce.second ? ce.first.data() : "<not constant>", rt_kind, rt.data(), thrown.c_str());
    }
    #ifdef SN_VERBOSE
    else
    {
        std::printf("ok       %-28s [%d] \"%s\"%s\n", label, rt_kind, rt.data(), ce.second ? "" : " (handler call not constant)");
    }
    #endif
}

template <typename B>
constexpr auto in(const bool rt, const B v) -> B
{
    return rt ? sn::opaque(v) : v;
}

// A case: T is ALIAS<H> for the handler side and ALIAS<> for the throwing side
#define HCASE(id, ALIAS, BASIS, A, Bv, EXPR)                                              \
    struct id                                                                             \
    {                                                                                     \
        template <typename T>                                                             \
        static constexpr auto eval(const bool rt) -> T                                    \
        {                                                                                 \
            using Bt = BASIS;                                                             \
            T x {in<Bt>(rt, A)};                                                          \
            T y {in<Bt>(rt, Bv)};                                                         \
            static_cast<void>(x);                                                         \
            static_cast<void>(y);                                                         \
            return EXPR;                                                                  \
        }                                                                                 \
        template <typename H>                                                             \
        static constexpr auto run(const bool rt) -> int                                   \
        {                                                                                 \
            return static_cast<int>(static_cast<BASIS>(eval<ALIAS<H>>(rt)));              \
        }                                                                                 \
        static void throwing()                                                            \
        {                                                                                 \
            static_cast<void>(eval<ALIAS<>>(true));                                       \
        }                                                                                 \
    };

#define MAXOF(Bt) std::numeric_limits<Bt>::max()
#define MINOF(Bt) std::numeric_limits<Bt>::min()

#define UNSIGNED_CASES(P, ALIAS, BASIS)                                                   \
    HCASE(P##_add, ALIAS, BASIS, MAXOF(Bt), Bt {1}, x + y)                                \
    HCASE(P##_sub, ALIAS, BASIS, Bt {0}, Bt {1}, x - y)                                   \
    HCASE(P##_mul, ALIAS, BASIS, MAXOF(Bt), Bt {2}, x * y)                                \
    HCASE(P##_div, ALIAS, BASIS, Bt {1}, Bt {0}, x / y)                                   \
    HCASE(P##_mod, ALIAS, BASIS, Bt {1}, Bt {0}, x % y)                                   \
    HCASE(P##_inc, ALIAS, BASIS, MAXOF(Bt), Bt {0}, ++x)                                  \
    HCASE(P##_dec, ALIAS, BASIS, Bt {0}, Bt {0}, --x)                                     \
    HCASE(P##_shl, ALIAS, BASIS, Bt {1}, Bt {200}, x << y)                                \
    HCASE(P##_shr, ALIAS, BASIS, Bt {1}, Bt {200}, x >> y)                                \
    HCASE(P##_cadd, ALIAS, BASIS, MAXOF(Bt), Bt {1}, x += y)                              \
    HCASE(P##_cdiv, ALIAS, BASIS, Bt {1}, Bt {0}, x /= y)

#define SIGNED_CASES(P, ALIAS, BASIS)                                                     \
    HCASE(P##_add, ALIAS, BASIS, MAXOF(Bt), Bt {1}, x + y)                                \
    HCASE(P##_addu, ALIAS, BASIS, MINOF(Bt), Bt {-1}, x + y)                              \
    HCASE(P##_sub, ALIAS, BASIS, MAXOF(Bt), Bt {-1}, x - y)                               \
    HCASE(P##_subu, ALIAS, BASIS, MINOF(Bt), Bt {1}, x - y)                               \
    HCASE(P##_mul, ALIAS, BASIS, MAXOF(Bt), Bt {2}, x * y)                                \
    HCASE(P##_mulu, ALIAS, BASIS, MINOF(Bt), Bt {2}, x * y)                               \
    HCASE(P##_div, ALIAS, BASIS, Bt {1}, Bt {0}, x / y)                                   \
    HCASE(P##_divo, ALIAS, BASIS, MINOF(Bt), Bt {-1}, x / y)                              \
    HCASE(P##_mod, ALIAS, BASIS, Bt {1}, Bt {0}, x % y)                                   \
    HCASE(P##_modo, ALIAS, BASIS, MINOF(Bt), Bt {-1}, x % y)                              \
    HCASE(P##_inc, ALIAS, BASIS, MAXOF(Bt), Bt {0}, ++x)                                  \
    HCASE(P##_dec, ALIAS, BASIS, MINOF(Bt), Bt {0}, --x)                                  \
    HCASE(P##_neg, ALIAS, BASIS, MINOF(Bt), Bt {0}, -x)

#define FLOAT_CASES(P, ALIAS, BASIS)                                                      \
    HCASE(P##_nan_add, ALIAS, BASIS, std::numeric_limits<Bt>::quiet_NaN(), Bt {1}, x + y) \
    HCASE(P##_snan_sub, ALIAS, BASIS, std::numeric_limits<Bt>::signaling_NaN(), Bt {1}, x - y) \
    HCASE(P##_inf_mul, ALIAS, BASIS, std::numeric_limits<Bt>::infinity(), Bt {1}, x * y)  \
    HCASE(P##_ninf_div, ALIAS, BASIS, -std::numeric_limits<Bt>::infinity(), Bt {1}, x / y) \
    HCASE(P##_ovf_add, ALIAS, BASIS, MAXOF(Bt), MAXOF(Bt), x + y)                         \
    HCASE(P##_ovf_mul, ALIAS, BASIS, MAXOF(Bt), MAXOF(Bt), x * y)                         \
    HCASE(P##_div0, ALIAS, BASIS, Bt {1}, Bt {0}, x / y)                                  \
    HCASE(P##_zero_div0, ALIAS, BASIS, Bt {0}, Bt {0}, x / y)                             \
    HCASE(P##_inf_sub, ALIAS, BASIS, std::numeric_limits<Bt>::infinity(), std::numeric_limits<Bt>::infinity(), x - y)

using b128u = boost::int128::uint128;
using b128i = boost::int128::int128;

UNSIGNED_CASES(u8c, basic_u8, std::uint8_t)
UNSIGNED_CASES(u16c, basic_u16, std::uint16_t)
UNSIGNED_CASES(u32c, basic_u32, std::uint32_t)
UNSIGNED_CASES(u64c, basic_u64, std::uint64_t)
UNSIGNED_CASES(u128c, basic_u128, b128u)
SIGNED_CASES(i8c, basic_i8, std::int8_t)
SIGNED_CASES(i16c, basic_i16, std::int16_t)
SIGNED_CASES(i32c, basic_i32, std::int32_t)
SIGNED_CASES(i64c, basic_i64, std::int64_t)
SIGNED_CASES(i128c, basic_i128, b128i)
FLOAT_CASES(f32c, basic_f32, float)
FLOAT_CASES(f64c, basic_f64, double)

#define RUN_UNSIGNED(P, name)                                                             \
    check<P##_add>(name " +"); check<P##_sub>(name " -"); check<P##_mul>(name " *");      \
    check<P##_div>(name " / 0"); check<P##_mod>(name " % 0"); check<P##_inc>(name " ++"); \
    check<P##_dec>(name " --"); check<P##_shl>(name " <<"); check<P##_shr>(name " >>");   \
    check<P##_cadd>(name " +="); check<P##_cdiv>(name " /= 0");

#define RUN_SIGNED(P, name)                                                               \
    check<P##_add>(name " + over"); check<P##_addu>(name " + under"); check<P##_sub>(name " - over"); \
    check<P##_subu>(name " - under"); check<P##_mul>(name " * over"); check<P##_mulu>(name " * under"); \
    check<P##_div>(name " / 0"); check<P##_divo>(name " MIN / -1"); check<P##_mod>(name " % 0"); \
    check<P##_modo>(name " MIN % -1"); check<P##_inc>(name " ++"); check<P##_dec>(name " --"); \
    check<P##_neg>(name " -MIN");

#define RUN_FLOAT(P, name)                                                                \
    check<P##_nan_add>(name " nan + 1"); check<P##_snan_sub>(name " snan - 1"); check<P##_inf_mul>(name " inf * 1"); \
    check<P##_ninf_div>(name " -inf / 1"); check<P##_ovf_add>(name " max + max"); check<P##_ovf_mul>(name " max * max"); \
    check<P##_div0>(name " 1 / 0"); check<P##_zero_div0>(name " 0 / 0"); check<P##_inf_sub>(name " inf - inf");

int main()
{
    RUN_UNSIGNED(u8c, "u8") RUN_UNSIGNED(u16c, "u16") RUN_UNSIGNED(u32c, "u32") RUN_UNSIGNED(u64c, "u64") RUN_UNSIGNED(u128c, "u128")
    RUN_SIGNED(i8c, "i8") RUN_SIGNED(i16c, "i16") RUN_SIGNED(i32c, "i32") RUN_SIGNED(i64c, "i64") RUN_SIGNED(i128c, "i128")
    RUN_FLOAT(f32c, "f32") RUN_FLOAT(f64c, "f64")
    std::printf("cases %d, mismatches %d, handler call not constant %d\n", n_cases, n_bad, n_nc);
    return n_bad != 0 ? 1 : 0;
}
