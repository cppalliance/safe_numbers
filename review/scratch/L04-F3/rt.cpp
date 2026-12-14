// L04-F3 H3/H4: broad runtime driver. Every result (value, pair, optional, exception type and
// text) is folded into a per-category hash. The program is run under the sanitizer configs
// (UB and memory errors on the runtime-only paths), and its output is compared between
// optimization levels and between -ftrivial-auto-var-init=pattern and =zero (uninitialized reads).
// It checks no value against an oracle: the earlier L04 hunts did that.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include "oracle/edge_values.hpp"

#include <array>
#include <bit>
#include <compare>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <format>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using namespace boost::safe_numbers;
namespace sd = boost::safe_numbers::simd;
using boost::charconv::to_chars;
using boost::charconv::from_chars;

// ---------------------------------------------------------------- folding

struct sink_t
{
    std::uint64_t h {0xcbf29ce484222325ULL};
    std::uint64_t n {0};
    std::uint64_t exc {0};
};

static std::map<std::string, sink_t> g_sinks;

static void mix(sink_t& s, const void* p, const std::size_t len)
{
    const auto* b {static_cast<const unsigned char*>(p)};
    for (std::size_t i {0}; i < len; ++i)
    {
        s.h ^= b[i];
        s.h *= 0x100000001b3ULL;
    }
}

static void mix64(sink_t& s, const std::uint64_t v)
{
    mix(s, &v, sizeof(v));
}

template <class X>
struct is_pair : std::false_type {};
template <class A, class B>
struct is_pair<std::pair<A, B>> : std::true_type {};
template <class X>
struct is_opt : std::false_type {};
template <class A>
struct is_opt<std::optional<A>> : std::true_type {};
template <class X>
struct is_arr : std::false_type {};
template <class A, std::size_t M>
struct is_arr<std::array<A, M>> : std::true_type {};

template <class X>
void fold(sink_t& s, const X& x)
{
    if constexpr (std::is_same_v<X, bool>)
    {
        mix64(s, x ? 1U : 0U);
    }
    else if constexpr (std::is_same_v<X, std::string>)
    {
        mix64(s, x.size());
        mix(s, x.data(), x.size());
    }
    else if constexpr (std::is_same_v<X, std::byte>)
    {
        mix64(s, static_cast<std::uint64_t>(x));
    }
    else if constexpr (std::is_same_v<X, std::strong_ordering>)
    {
        mix64(s, x < 0 ? 1U : x > 0 ? 2U : 3U);
    }
    else if constexpr (std::is_same_v<X, std::partial_ordering>)
    {
        mix64(s, x < 0 ? 1U : x > 0 ? 2U : x == 0 ? 3U : 4U);
    }
    else if constexpr (std::is_same_v<X, float> || std::is_same_v<X, double>)
    {
        // every NaN folds to one tag: payload propagation may differ with operand order
        if (x != x)
        {
            mix64(s, 0x7ff8dead00000000ULL);
        }
        else if constexpr (std::is_same_v<X, float>)
        {
            mix64(s, std::bit_cast<std::uint32_t>(x));
        }
        else
        {
            mix64(s, std::bit_cast<std::uint64_t>(x));
        }
    }
    else if constexpr (std::is_integral_v<X> || std::is_enum_v<X>)
    {
        mix64(s, static_cast<std::uint64_t>(x));
    }
    else if constexpr (std::is_same_v<X, boost::int128::uint128> || std::is_same_v<X, boost::int128::int128>)
    {
        mix64(s, static_cast<std::uint64_t>(x.high));
        mix64(s, static_cast<std::uint64_t>(x.low));
    }
    else if constexpr (is_pair<X>::value)
    {
        fold(s, x.first);
        fold(s, x.second);
    }
    else if constexpr (is_opt<X>::value)
    {
        mix64(s, x.has_value() ? 1U : 0U);
        if (x.has_value())
        {
            fold(s, *x);
        }
    }
    else if constexpr (is_arr<X>::value)
    {
        for (const auto& e : x)
        {
            fold(s, e);
        }
    }
    else if constexpr (requires { typename X::mask_type; typename X::storage_type; })
    {
        // simd::vec
        using A = std::array<typename X::basis_type, static_cast<std::size_t>(X::size())>;
        fold(s, static_cast<A>(x));
    }
    else if constexpr (requires { typename X::lane_type; })
    {
        // array backend mask
        for (int i {0}; i < X::size(); ++i)
        {
            mix64(s, x[i] ? 1U : 0U);
        }
    }
    else if constexpr (requires { x.trimmed_number; })
    {
        fold(s, x.trimmed_number);
        mix64(s, x.number_of_removed_zeros);
    }
    else if constexpr (boost::safe_numbers::detail::is_library_type_v<X>)
    {
        fold(s, static_cast<boost::safe_numbers::detail::underlying_type_t<X>>(x));
    }
    else
    {
        static_assert(sizeof(X) == 0, "fold: unsupported type");
    }
}

static void fold_exc(sink_t& s, const int tag, const char* what)
{
    ++s.exc;
    mix64(s, 0xE000U + static_cast<unsigned>(tag));
    mix(s, what, std::strlen(what));
}

template <class F>
void run(const std::string& cat, F&& f)
{
    auto& s {g_sinks[cat]};
    ++s.n;
    try
    {
        fold(s, f());
    }
    catch (const std::overflow_error& e) { fold_exc(s, 1, e.what()); }
    catch (const std::underflow_error& e) { fold_exc(s, 2, e.what()); }
    catch (const std::domain_error& e) { fold_exc(s, 3, e.what()); }
    catch (const std::invalid_argument& e) { fold_exc(s, 4, e.what()); }
    catch (const std::out_of_range& e) { fold_exc(s, 5, e.what()); }
    catch (const std::exception& e) { fold_exc(s, 6, e.what()); }
}

// A handler that returns the fallback, so every failing operation still yields a value
struct fb
{
    template <class T>
    constexpr auto on_error(error_kind, const T v, const char*) const noexcept -> T
    {
        return v;
    }
};

// ---------------------------------------------------------------- edge values

template <class B>
auto edges() -> std::vector<B>
{
    std::vector<B> out {};
    const auto add {[&out](const B v)
    {
        for (const auto& x : out)
        {
            if (x == v)
            {
                return;
            }
        }
        out.push_back(v);
    }};

    if constexpr (std::is_same_v<B, boost::int128::uint128>)
    {
        const std::uint64_t w[] {0U, 1U, 2U, 3U, 10U, 0xFFFFFFFFULL, 0x100000000ULL, 0x7FFFFFFFFFFFFFFFULL,
                                 0x8000000000000000ULL, 0xFFFFFFFFFFFFFFFEULL, 0xFFFFFFFFFFFFFFFFULL};
        for (const auto hi : w)
        {
            for (const auto lo : w)
            {
                add(B {hi, lo});
            }
        }
    }
    else if constexpr (std::is_same_v<B, boost::int128::int128>)
    {
        const std::uint64_t w[] {0U, 1U, 2U, 3U, 10U, 0xFFFFFFFFULL, 0x100000000ULL, 0x7FFFFFFFFFFFFFFFULL,
                                 0x8000000000000000ULL, 0xFFFFFFFFFFFFFFFEULL, 0xFFFFFFFFFFFFFFFFULL};
        for (const auto hi : w)
        {
            for (const auto lo : w)
            {
                add(B {static_cast<std::int64_t>(hi), lo});
            }
        }
    }
    else
    {
        using U = std::make_unsigned_t<B>;
        constexpr int bits {static_cast<int>(sizeof(B) * 8)};
        const int ks[] {0, 1, 2, 3, bits / 2 - 1, bits / 2, bits / 2 + 1, bits - 2, bits - 1};
        for (const int k : ks)
        {
            const U p {static_cast<U>(U {1} << k)};
            for (const U v : {static_cast<U>(p - 1U), p, static_cast<U>(p + 1U)})
            {
                add(static_cast<B>(v));
                add(static_cast<B>(static_cast<U>(~v + 1U))); // negation modulo 2^N
            }
        }
        for (const unsigned v : {0U, 5U, 7U, 10U, 13U, 100U, 127U, 128U, 200U, 255U})
        {
            add(static_cast<B>(v));
        }
        add(std::numeric_limits<B>::max());
        add(static_cast<B>(std::numeric_limits<B>::max() - 1));
        add(std::numeric_limits<B>::min());
        add(static_cast<B>(std::numeric_limits<B>::min() + 1));
        add(static_cast<B>(std::numeric_limits<B>::max() / 3));
        add(static_cast<B>(std::numeric_limits<B>::max() / 10));
    }
    return out;
}

template <class T>
using basis_of = typename T::basis_type;

template <class T>
auto mk(const basis_of<T> v) -> T
{
    return T {sn::opaque(v)};
}

// ---------------------------------------------------------------- integers

template <class T>
void int_ops(const std::string& name, const bool full)
{
    using B = basis_of<T>;
    constexpr bool sgn {std::numeric_limits<T>::is_signed};
    constexpr bool wide {sizeof(B) > 8};
    const auto ev {edges<B>()};

    for (const auto av : ev)
    {
        for (const auto bv : ev)
        {
            const T a {mk<T>(av)};
            const T b {mk<T>(bv)};

            run(name + "/op", [&] { return a + b; });
            run(name + "/op", [&] { return a - b; });
            run(name + "/op", [&] { return a * b; });
            run(name + "/op", [&] { return a / b; });
            run(name + "/op", [&] { return a % b; });
            run(name + "/op=", [&] { auto x {a}; x += b; return x; });
            run(name + "/op=", [&] { auto x {a}; x -= b; return x; });
            run(name + "/op=", [&] { auto x {a}; x *= b; return x; });
            run(name + "/op=", [&] { auto x {a}; x /= b; return x; });
            run(name + "/op=", [&] { auto x {a}; x %= b; return x; });
            run(name + "/cmp", [&] { return a <=> b; });
            run(name + "/cmp", [&] { return a == b; });
            run(name + "/cmp", [&] { return a < b; });
            if constexpr (!sgn)
            {
                run(name + "/shift", [&] { return a << b; });
                run(name + "/shift", [&] { return a >> b; });
                run(name + "/shift", [&] { auto x {a}; x <<= b; return x; });
                run(name + "/shift", [&] { auto x {a}; x >>= b; return x; });
                run(name + "/bitop", [&] { return a & b; });
                run(name + "/bitop", [&] { return a | b; });
                run(name + "/bitop", [&] { return a ^ b; });
            }

            run(name + "/named", [&] { return saturating_add(a, b); });
            run(name + "/named", [&] { return saturating_sub(a, b); });
            run(name + "/named", [&] { return saturating_mul(a, b); });
            run(name + "/named", [&] { return saturating_div(a, b); });
            run(name + "/named", [&] { return saturating_mod(a, b); });
            run(name + "/named", [&] { return overflowing_add(a, b); });
            run(name + "/named", [&] { return overflowing_sub(a, b); });
            run(name + "/named", [&] { return overflowing_mul(a, b); });
            run(name + "/named", [&] { return overflowing_div(a, b); });
            run(name + "/named", [&] { return overflowing_mod(a, b); });
            run(name + "/named", [&] { return checked_add(a, b); });
            run(name + "/named", [&] { return checked_sub(a, b); });
            run(name + "/named", [&] { return checked_mul(a, b); });
            run(name + "/named", [&] { return checked_div(a, b); });
            run(name + "/named", [&] { return checked_mod(a, b); });
            if constexpr (!wide)
            {
                run(name + "/named", [&] { return widening_add(a, b); });
                run(name + "/named", [&] { return widening_mul(a, b); });
                run(name + "/generic", [&] { return add<overflow_policy::widen>(a, b); });
                run(name + "/generic", [&] { return mul<overflow_policy::widen>(a, b); });
            }
            if constexpr (!sgn)
            {
                run(name + "/named", [&] { return saturating_shl(a, b); });
                run(name + "/named", [&] { return saturating_shr(a, b); });
                run(name + "/named", [&] { return overflowing_shl(a, b); });
                run(name + "/named", [&] { return overflowing_shr(a, b); });
                run(name + "/named", [&] { return checked_shl(a, b); });
                run(name + "/named", [&] { return checked_shr(a, b); });
                run(name + "/generic", [&] { return shl<overflow_policy::saturate>(a, b); });
                run(name + "/generic", [&] { return shl<overflow_policy::overflow_tuple>(a, b); });
                run(name + "/generic", [&] { return shl<overflow_policy::checked>(a, b); });
                run(name + "/generic", [&] { return shl<overflow_policy::throw_exception>(a, b); });
                run(name + "/generic", [&] { return shr<overflow_policy::saturate>(a, b); });
                run(name + "/generic", [&] { return shr<overflow_policy::overflow_tuple>(a, b); });
                run(name + "/generic", [&] { return shr<overflow_policy::checked>(a, b); });
                run(name + "/generic", [&] { return shr<overflow_policy::throw_exception>(a, b); });
            }
            run(name + "/generic", [&] { return add<overflow_policy::saturate>(a, b); });
            run(name + "/generic", [&] { return add<overflow_policy::overflow_tuple>(a, b); });
            run(name + "/generic", [&] { return add<overflow_policy::checked>(a, b); });
            run(name + "/generic", [&] { return add<overflow_policy::throw_exception>(a, b); });
            run(name + "/generic", [&] { return sub<overflow_policy::saturate>(a, b); });
            run(name + "/generic", [&] { return sub<overflow_policy::overflow_tuple>(a, b); });
            run(name + "/generic", [&] { return sub<overflow_policy::checked>(a, b); });
            run(name + "/generic", [&] { return sub<overflow_policy::throw_exception>(a, b); });
            run(name + "/generic", [&] { return mul<overflow_policy::saturate>(a, b); });
            run(name + "/generic", [&] { return mul<overflow_policy::overflow_tuple>(a, b); });
            run(name + "/generic", [&] { return mul<overflow_policy::checked>(a, b); });
            run(name + "/generic", [&] { return mul<overflow_policy::throw_exception>(a, b); });
            run(name + "/generic", [&] { return div<overflow_policy::saturate>(a, b); });
            run(name + "/generic", [&] { return div<overflow_policy::overflow_tuple>(a, b); });
            run(name + "/generic", [&] { return div<overflow_policy::checked>(a, b); });
            run(name + "/generic", [&] { return div<overflow_policy::throw_exception>(a, b); });
            run(name + "/generic", [&] { return mod<overflow_policy::saturate>(a, b); });
            run(name + "/generic", [&] { return mod<overflow_policy::overflow_tuple>(a, b); });
            run(name + "/generic", [&] { return mod<overflow_policy::checked>(a, b); });
            run(name + "/generic", [&] { return mod<overflow_policy::throw_exception>(a, b); });

            if (full)
            {
                run(name + "/num", [&] { return midpoint(a, b); });
                // gcd and lcm: an operand equal to MIN and an lcm that does not fit are finding L04-F3-01
                // (UB and abort inside std::gcd / std::lcm), so only the remaining inputs run here
                {
                    bool has_min {false};
                    if constexpr (sgn)
                    {
                        has_min = av == std::numeric_limits<B>::min() || bv == std::numeric_limits<B>::min();
                    }
                    if (!has_min)
                    {
                        run(name + "/num", [&] { return gcd(a, b); });
                        const auto g {gcd(a, b)};
                        bool fits {true};
                        if (g != mk<T>(B {0}))
                        {
                            const auto zero {mk<T>(B {0})};
                            const auto aa {a < zero ? checked_sub(zero, a) : std::optional<T> {a}};
                            const auto bb {b < zero ? checked_sub(zero, b) : std::optional<T> {b}};
                            fits = aa.has_value() && bb.has_value() && checked_mul(*aa / g, *bb).has_value();
                        }
                        if (fits)
                        {
                            run(name + "/num", [&] { return lcm(a, b); });
                        }
                    }
                }
                if constexpr (!sgn)
                {
                    run(name + "/util2", [&] { return abs_diff(a, b); });
                    run(name + "/util2", [&] { return ilog(a, b); });
                    run(name + "/util2", [&] { return ipow(a, b); });
                    // div_ceil and next_multiple_of are noexcept and terminate on an inner error (D-15): valid inputs only
                    if (bv != B {0})
                    {
                        run(name + "/util2", [&] { return div_ceil(a, b); });
                        const auto q {checked_div(a, b)};
                        const auto r {checked_mod(a, b)};
                        const auto up {static_cast<B>(*r) != B {0} ? checked_add(*q, mk<T>(B {1})) : q};
                        if (up.has_value() && checked_mul(*up, b).has_value())
                        {
                            run(name + "/util2", [&] { return next_multiple_of(a, b); });
                        }
                    }
                }
            }
        }

        const T a {mk<T>(av)};
        run(name + "/unary", [&] { auto x {a}; ++x; return x; });
        run(name + "/unary", [&] { auto x {a}; const auto y {x++}; return std::pair {x, y}; });
        run(name + "/unary", [&] { auto x {a}; --x; return x; });
        run(name + "/unary", [&] { auto x {a}; const auto y {x--}; return std::pair {x, y}; });
        run(name + "/unary", [&] { return +a; });
        if constexpr (sgn)
        {
            run(name + "/unary", [&] { return -a; });
            run(name + "/conv", [&] { return static_cast<std::int8_t>(a); });
            run(name + "/conv", [&] { return static_cast<std::int16_t>(a); });
            run(name + "/conv", [&] { return static_cast<std::int32_t>(a); });
            run(name + "/conv", [&] { return static_cast<std::int64_t>(a); });
            run(name + "/conv", [&] { return static_cast<boost::int128::int128>(a); });
        }
        else
        {
            run(name + "/unary", [&] { return ~a; });
            run(name + "/conv", [&] { return static_cast<std::uint8_t>(a); });
            run(name + "/conv", [&] { return static_cast<std::uint16_t>(a); });
            run(name + "/conv", [&] { return static_cast<std::uint32_t>(a); });
            run(name + "/conv", [&] { return static_cast<std::uint64_t>(a); });
            run(name + "/conv", [&] { return static_cast<boost::int128::uint128>(a); });
        }

        if (full)
        {
            if constexpr (!sgn)
            {
                run(name + "/bit", [&] { return has_single_bit(a); });
                run(name + "/bit", [&] { return bit_floor(a); });
                run(name + "/bit", [&] { return bit_width(a); });
                run(name + "/bit", [&] { return countl_zero(a); });
                run(name + "/bit", [&] { return countl_one(a); });
                run(name + "/bit", [&] { return countr_zero(a); });
                run(name + "/bit", [&] { return countr_one(a); });
                run(name + "/bit", [&] { return popcount(a); });
                // bit_ceil is documented as undefined when the result is not representable (C.BIT.CEIL.1 (a))
                if (av <= static_cast<B>(std::numeric_limits<B>::max() / B {2} + B {1}))
                {
                    run(name + "/bit", [&] { return bit_ceil(a); });
                }
                for (const int s : {-200, -129, -128, -65, -64, -33, -32, -9, -8, -1, 0, 1, 7, 8, 15, 16, 31, 32, 63, 64, 65, 127, 128, 129, 200,
                                    std::numeric_limits<int>::max(), std::numeric_limits<int>::min() + 1})
                {
                    // s == INT_MIN is finding L04-F3-02 (negation of INT_MIN inside boost::core::rotl)
                    run(name + "/rot", [&] { return rotl(a, sn::opaque(s)); });
                    run(name + "/rot", [&] { return rotr(a, sn::opaque(s)); });
                }
                run(name + "/bit", [&] { return byteswap(a); });
                run(name + "/bit", [&] { return bitswap(a); });
                run(name + "/util1", [&] { return isqrt(a); });
                run(name + "/util1", [&] { return remove_trailing_zeros(a); });
                run(name + "/util1", [&] { return is_power_10(a); });
                run(name + "/util1", [&] { return is_power_2(a); });
                run(name + "/util1", [&] { return ilog2(a); });
                run(name + "/util1", [&] { return ilog10(a); });
            }
            if constexpr (!std::is_same_v<B, boost::int128::int128>)
            {
                if constexpr (sgn)
                {
                    run(name + "/bit", [&] { return byteswap(a); });
                }
                run(name + "/bytes", [&] { return to_be(a); });
                run(name + "/bytes", [&] { return from_be(a); });
                run(name + "/bytes", [&] { return to_le(a); });
                run(name + "/bytes", [&] { return from_le(a); });
                run(name + "/bytes", [&] { return to_be_bytes(a); });
                run(name + "/bytes", [&] { return to_le_bytes(a); });
                run(name + "/bytes", [&] { return to_ne_bytes(a); });
                run(name + "/bytes", [&] { const auto y {to_be_bytes(a)}; return from_be_bytes<T>(std::span<const std::byte, sizeof(T)> {y}); });
                run(name + "/bytes", [&] { const auto y {to_le_bytes(a)}; return from_le_bytes<T>(std::span<const std::byte, sizeof(T)> {y}); });
                run(name + "/bytes", [&] { const auto y {to_ne_bytes(a)}; return from_ne_bytes<T>(std::span<const std::byte, sizeof(T)> {y}); });
                run(name + "/bytes", [&] { const auto y {to_le_bytes(a)}; return from_le_bytes<T>(std::span<const std::byte> {y}); });
                // a dynamic span of the wrong size
                run(name + "/bytes", [&] { const std::vector<std::byte> y(sizeof(T) + 1U, std::byte {0x5a}); return from_be_bytes<T>(std::span<const std::byte> {y}); });
                run(name + "/bytes", [&] { const std::vector<std::byte> y(sizeof(T) - 1U, std::byte {0x5a}); return from_le_bytes<T>(std::span<const std::byte> {y}); });
            }

            // text: exact-size heap buffers, so a write past the end is seen by ASan
            for (const int base : {2, 3, 7, 8, 10, 16, 36})
            {
                char big[200] {};
                const auto r {to_chars(big, big + sizeof(big), a, base)};
                const auto len {static_cast<std::size_t>(r.ptr - big)};
                run(name + "/chars", [&] { return std::string(big, len); });
                for (std::size_t k {0}; k <= len; ++k)
                {
                    std::vector<char> small(k);
                    const auto rs {to_chars(small.data(), small.data() + k, a, base)};
                    run(name + "/chars", [&] { return std::pair {static_cast<int>(rs.ec), static_cast<std::int64_t>(rs.ptr - small.data())}; });
                    if (k == len)
                    {
                        T back {};
                        const auto rf {from_chars(small.data(), small.data() + k, back, base)};
                        run(name + "/chars", [&] { return std::pair {std::pair {static_cast<int>(rf.ec), static_cast<std::int64_t>(rf.ptr - small.data())}, back}; });
                    }
                }
                // one more digit: out of range or a larger value
                std::vector<char> more(big, big + len);
                more.push_back('1');
                T over {};
                const auto ro {from_chars(more.data(), more.data() + more.size(), over, base)};
                run(name + "/chars", [&] { return std::pair {static_cast<int>(ro.ec), static_cast<std::int64_t>(ro.ptr - more.data())}; });
            }
            run(name + "/hash", [&] { return std::hash<T> {}(a) == std::hash<T> {}(mk<T>(av)); });
            run(name + "/fmt", [&] { return std::format("{}|{:>45}|{:<5}|", a, a, a); });
            run(name + "/fmt", [&] { std::ostringstream os {}; os << a << ' ' << std::hex << a << ' ' << std::oct << std::showbase << a; return os.str(); });
        }
    }
}

// ---------------------------------------------------------------- floats

template <class T>
void float_ops(const std::string& name, const bool full)
{
    using B = basis_of<T>;
    using bits_t = std::conditional_t<std::is_same_v<B, float>, std::uint32_t, std::uint64_t>;
    std::vector<B> ev {};
    for (const auto bits : sn::edges::float_edges<B>)
    {
        ev.push_back(std::bit_cast<B>(static_cast<bits_t>(bits)));
    }
    for (const double v : {1.5, -2.25, 1e10, 3.0, 0.1, -0.5, 255.0, 1e-30, 709.0, -745.0, 2.5, 171.0})
    {
        ev.push_back(static_cast<B>(v));
    }

    for (const auto av : ev)
    {
        const T a {mk<T>(av)};
        for (const auto bv : ev)
        {
            const T b {mk<T>(bv)};
            run(name + "/op", [&] { return a + b; });
            run(name + "/op", [&] { return a - b; });
            run(name + "/op", [&] { return a * b; });
            run(name + "/op", [&] { return a / b; });
            run(name + "/cmp", [&] { return a <=> b; });
            run(name + "/cmp", [&] { return a == b; });
            run(name + "/cmp", [&] { return a < b; });
            run(name + "/cmp", [&] { return a >= b; });
            run(name + "/ovf", [&] { return overflowing_add(a, b); });
            run(name + "/ovf", [&] { return overflowing_sub(a, b); });
            run(name + "/ovf", [&] { return overflowing_mul(a, b); });
            run(name + "/ovf", [&] { return overflowing_div(a, b); });
            run(name + "/pred", [&] { return isunordered(a, b); });
            run(name + "/pred", [&] { return isgreater(a, b); });
            run(name + "/pred", [&] { return isgreaterequal(a, b); });
            run(name + "/pred", [&] { return isless(a, b); });
            run(name + "/pred", [&] { return islessequal(a, b); });
            run(name + "/pred", [&] { return islessgreater(a, b); });
            if (full)
            {
                run(name + "/cmath2", [&] { return atan2(a, b); });
                run(name + "/cmath2", [&] { return pow(a, b); });
                run(name + "/cmath2", [&] { return hypot(a, b); });
                run(name + "/cmath2", [&] { return fmod(a, b); });
                run(name + "/cmath2", [&] { return remainder(a, b); });
                run(name + "/cmath2", [&] { return fdim(a, b); });
                run(name + "/cmath2", [&] { return fmin(a, b); });
                run(name + "/cmath2", [&] { return fmax(a, b); });
                run(name + "/cmath2", [&] { return copysign(a, b); });
                run(name + "/cmath2", [&] { return nextafter(a, b); });
                run(name + "/cmath2", [&] { return fma(a, b, a); });
                run(name + "/cmath2", [&] { return fma(a, a, b); });
            }
        }

        run(name + "/pred", [&] { return isnan(a); });
        run(name + "/pred", [&] { return isinf(a); });
        run(name + "/pred", [&] { return isfinite(a); });
        run(name + "/pred", [&] { return isnormal(a); });
        run(name + "/pred", [&] { return signbit(a); });
        run(name + "/pred", [&] { return fpclassify(a); });
        if (full)
        {
#define SN_U(fn) run(name + "/cmath1", [&] { return fn(a); })
            SN_U(sin); SN_U(cos); SN_U(tan); SN_U(asin); SN_U(acos); SN_U(atan);
            SN_U(sinh); SN_U(cosh); SN_U(tanh); SN_U(asinh); SN_U(acosh); SN_U(atanh);
            SN_U(exp); SN_U(exp2); SN_U(expm1); SN_U(log); SN_U(log2); SN_U(log10); SN_U(log1p); SN_U(logb);
            SN_U(sqrt); SN_U(cbrt); SN_U(erf); SN_U(erfc); SN_U(tgamma); SN_U(lgamma);
            SN_U(floor); SN_U(ceil); SN_U(trunc); SN_U(round); SN_U(nearbyint); SN_U(rint); SN_U(abs); SN_U(fabs);
            SN_U(lround); SN_U(llround); SN_U(lrint); SN_U(llrint); SN_U(ilogb);
#undef SN_U
            for (const int e : {-100000, -2200, -1075, -1074, -150, -1, 0, 1, 127, 128, 1023, 1024, 2200, 100000,
                                std::numeric_limits<int>::max(), std::numeric_limits<int>::min()})
            {
                run(name + "/scale", [&] { return ldexp(a, sn::opaque(e)); });
                run(name + "/scale", [&] { return scalbn(a, sn::opaque(e)); });
                run(name + "/scale", [&] { return scalbln(a, sn::opaque(static_cast<long>(e))); });
            }
            run(name + "/scale", [&] { return scalbln(a, sn::opaque(std::numeric_limits<long>::max())); });
            run(name + "/scale", [&] { return scalbln(a, sn::opaque(std::numeric_limits<long>::min())); });
            run(name + "/hash", [&] { return std::hash<T> {}(a) == std::hash<T> {}(mk<T>(av)); });
            run(name + "/fmt", [&] { return std::format("{}|{:e}|{:>30.3f}|", a, a, a); });
            run(name + "/fmt", [&] { std::ostringstream os {}; os << a; return os.str(); });
            {
                // ample buffer: the short-buffer behavior of the float text functions is L01-F2-03 and L01-F2-04
                std::vector<char> buf(512);
                const auto r {to_chars(buf.data(), buf.data() + buf.size(), a)};
                const auto len {static_cast<std::size_t>(r.ptr - buf.data())};
                run(name + "/chars", [&] { return std::string(buf.data(), len); });
                std::vector<char> exact(buf.data(), buf.data() + len);
                T back {mk<T>(B {7})};
                const auto rf {from_chars(exact.data(), exact.data() + exact.size(), back)};
                run(name + "/chars", [&] { return std::pair {std::pair {static_cast<int>(rf.ec), static_cast<std::int64_t>(rf.ptr - exact.data())}, back}; });
            }
        }
    }
}

// ---------------------------------------------------------------- bounded

template <class T, class U>
void bounded_ops(const std::string& name, const std::vector<U>& vals, const bool integer)
{
    for (const auto av : vals)
    {
        const T a {sn::opaque(av)};
        for (const auto bv : vals)
        {
            const T b {sn::opaque(bv)};
            run(name + "/op", [&] { return a + b; });
            run(name + "/op", [&] { return a - b; });
            run(name + "/op", [&] { return a * b; });
            run(name + "/op", [&] { return a / b; });
            run(name + "/op=", [&] { auto x {a}; x += b; return x; });
            run(name + "/op=", [&] { auto x {a}; x -= b; return x; });
            run(name + "/op=", [&] { auto x {a}; x *= b; return x; });
            run(name + "/op=", [&] { auto x {a}; x /= b; return x; });
            run(name + "/cmp", [&] { return a == b; });
            run(name + "/cmp", [&] { return a < b; });
            if constexpr (requires { a % b; })
            {
                if (integer)
                {
                    run(name + "/op", [&] { return a % b; });
                }
            }
        }
        if constexpr (requires (T x) { ++x; })
        {
            run(name + "/unary", [&] { auto x {a}; ++x; return x; });
            run(name + "/unary", [&] { auto x {a}; const auto y {x++}; return std::pair {x, y}; });
            run(name + "/unary", [&] { auto x {a}; --x; return x; });
            run(name + "/unary", [&] { auto x {a}; const auto y {x--}; return std::pair {x, y}; });
        }
        run(name + "/conv", [&] { return static_cast<U>(a); });
        run(name + "/hash", [&] { return std::hash<T> {}(a) == std::hash<T> {}(T {sn::opaque(av)}); });
        run(name + "/fmt", [&] { return std::format("{}", a); });
        run(name + "/fmt", [&] { std::ostringstream os {}; os << a; return os.str(); });
        {
            std::vector<char> buf(400);
            const auto r {to_chars(buf.data(), buf.data() + buf.size(), a)};
            const auto len {static_cast<std::size_t>(r.ptr - buf.data())};
            run(name + "/chars", [&] { return std::string(buf.data(), len); });
        }
    }
}

// ---------------------------------------------------------------- SIMD

template <class T, int N>
auto vec_of(const std::vector<basis_of<T>>& ev, const std::size_t start, const std::size_t stride) -> sd::vec<T, N>
{
    std::array<basis_of<T>, static_cast<std::size_t>(N)> a {};
    for (std::size_t i {0}; i < a.size(); ++i)
    {
        a[i] = sn::opaque(ev[(start + i * stride) % ev.size()]);
    }
    return sd::vec<T, N> {a};
}

template <class T, int N>
void simd_int_ops(const std::string& name)
{
    using B = basis_of<T>;
    using V = sd::vec<T, N>;
    constexpr bool sgn {std::numeric_limits<B>::is_signed};
    const auto ev {edges<B>()};
    const std::size_t m {ev.size()};

    for (std::size_t i {0}; i < m; ++i)
    {
        for (std::size_t j {0}; j < m; ++j)
        {
            // three shapes: same pair everywhere, sliding windows, one edge pair among small values
            for (int shape {0}; shape < 3; ++shape)
            {
                V a {};
                V b {};
                if (shape == 0)
                {
                    a = vec_of<T, N>(ev, i, 0);
                    b = vec_of<T, N>(ev, j, 0);
                }
                else if (shape == 1)
                {
                    a = vec_of<T, N>(ev, i, 1);
                    b = vec_of<T, N>(ev, j, 3);
                }
                else
                {
                    std::array<B, static_cast<std::size_t>(N)> x {};
                    std::array<B, static_cast<std::size_t>(N)> y {};
                    x.fill(B {3});
                    y.fill(B {2});
                    x[(i + j) % x.size()] = sn::opaque(ev[i]);
                    y[(i + j) % y.size()] = sn::opaque(ev[j]);
                    a = V {x};
                    b = V {y};
                }

                run(name + "/op", [&] { return a + b; });
                run(name + "/op", [&] { return a - b; });
                run(name + "/op", [&] { return a * b; });
                run(name + "/op", [&] { return a / b; });
                run(name + "/op", [&] { return a % b; });
                run(name + "/op", [&] { return a + b[0]; });
                run(name + "/op", [&] { return a[0] * b; });
                run(name + "/op=", [&] { auto x {a}; x += b; return x; });
                run(name + "/op=", [&] { auto x {a}; x -= b; return x; });
                run(name + "/op=", [&] { auto x {a}; x *= b; return x; });
                run(name + "/op=", [&] { auto x {a}; x /= b; return x; });
                run(name + "/op=", [&] { auto x {a}; x %= b; return x; });
                run(name + "/cmp", [&] { return std::pair {a == b, a < b}; });
                run(name + "/cmp", [&] { return std::pair {a != b, a >= b}; });
                run(name + "/named", [&] { return sd::saturating_add(a, b); });
                run(name + "/named", [&] { return sd::saturating_sub(a, b); });
                run(name + "/named", [&] { return sd::saturating_mul(a, b); });
                run(name + "/named", [&] { return sd::saturating_div(a, b); });
                run(name + "/named", [&] { return sd::saturating_mod(a, b); });
                run(name + "/named", [&] { return sd::overflowing_add(a, b); });
                run(name + "/named", [&] { return sd::overflowing_sub(a, b); });
                run(name + "/named", [&] { return sd::overflowing_mul(a, b); });
                run(name + "/named", [&] { return sd::overflowing_div(a, b); });
                run(name + "/named", [&] { return sd::overflowing_mod(a, b); });
                run(name + "/named", [&] { return sd::checked_add(a, b); });
                run(name + "/named", [&] { return sd::checked_sub(a, b); });
                run(name + "/named", [&] { return sd::checked_mul(a, b); });
                run(name + "/named", [&] { return sd::checked_div(a, b); });
                run(name + "/named", [&] { return sd::checked_mod(a, b); });
                run(name + "/generic", [&] { return sd::add<overflow_policy::throw_exception>(a, b); });
                run(name + "/generic", [&] { return sd::mul<overflow_policy::saturate>(a, b); });
                run(name + "/generic", [&] { return sd::sub<overflow_policy::overflow_tuple>(a, b); });
                run(name + "/generic", [&] { return sd::div<overflow_policy::checked>(a, b); });
                run(name + "/generic", [&] { return sd::mod<overflow_policy::throw_exception>(a, b); });
                if constexpr (sizeof(B) < 8)
                {
                    run(name + "/named", [&] { return sd::widening_add(a, b); });
                    run(name + "/named", [&] { return sd::widening_mul(a, b); });
                }
                if constexpr (!sgn)
                {
                    run(name + "/shift", [&] { return a << b; });
                    run(name + "/shift", [&] { return a >> b; });
                    run(name + "/shift", [&] { auto x {a}; x <<= b; return x; });
                    run(name + "/shift", [&] { auto x {a}; x >>= b; return x; });
                    run(name + "/shift", [&] { return sd::saturating_shl(a, b); });
                    run(name + "/shift", [&] { return sd::saturating_shr(a, b); });
                    run(name + "/shift", [&] { return sd::overflowing_shl(a, b); });
                    run(name + "/shift", [&] { return sd::overflowing_shr(a, b); });
                    run(name + "/shift", [&] { return sd::checked_shl(a, b); });
                    run(name + "/shift", [&] { return sd::checked_shr(a, b); });
                    run(name + "/bitop", [&] { return a & b; });
                    run(name + "/bitop", [&] { return a | b; });
                    run(name + "/bitop", [&] { return a ^ b; });
                    run(name + "/bitop", [&] { return ~a; });
                }
                else
                {
                    run(name + "/unary", [&] { return -a; });
                }
                run(name + "/unary", [&] { auto x {a}; ++x; return x; });
                run(name + "/unary", [&] { auto x {a}; const auto y {x--}; return std::pair {x, y}; });
                run(name + "/lane", [&] { return sd::min(a, b); });
                run(name + "/lane", [&] { return sd::max(a, b); });
                run(name + "/lane", [&] { return sd::select(a < b, a, b); });
                run(name + "/lane", [&] { return sd::clamp(a, sd::min(a, b), sd::max(a, b)); });
                run(name + "/reduce", [&] { return sd::reduce(a); });
                run(name + "/reduce", [&] { return sd::reduce(b, std::multiplies<> {}); });
                run(name + "/reduce", [&] { return std::pair {sd::reduce_min(a), sd::reduce_max(b)}; });
                run(name + "/mask", [&]
                {
                    const auto mk {a < b};
                    const int lo {sd::any_of(mk) ? sd::reduce_min_index(mk) : -7};
                    const int hi {sd::any_of(mk) ? sd::reduce_max_index(mk) : -7};
                    return std::pair {std::pair {sd::all_of(mk), sd::none_of(mk)}, std::pair {sd::reduce_count(mk), std::pair {lo, hi}}};
                });
            }
        }

        // loads and stores through exact-size heap ranges
        for (std::size_t len {0}; len <= static_cast<std::size_t>(N) + 2U; ++len)
        {
            std::vector<T> src {};
            for (std::size_t k {0}; k < len; ++k)
            {
                src.push_back(mk<T>(ev[(i + k) % m]));
            }
            run(name + "/load", [&] { return sd::partial_load<V>(src); });
            run(name + "/load", [&] { return sd::partial_load<V>(std::span<const T> {src}); });
            run(name + "/load", [&] { return sd::partial_load<V>(src.begin(), static_cast<std::ptrdiff_t>(len)); });
            if (len >= static_cast<std::size_t>(N))
            {
                run(name + "/load", [&] { return sd::unchecked_load<V>(src); });
                run(name + "/load", [&] { return sd::unchecked_load<V>(src.begin(), static_cast<std::ptrdiff_t>(len)); });
            }
            const V v {vec_of<T, N>(ev, i, 1)};
            run(name + "/store", [&]
            {
                std::vector<T> dst(len, mk<T>(B {9}));
                sd::partial_store(v, dst);
                std::uint64_t acc {0};
                for (const auto& e : dst)
                {
                    acc = acc * 1099511628211ULL + static_cast<std::uint64_t>(static_cast<B>(e));
                }
                return acc;
            });
            run(name + "/store", [&]
            {
                std::vector<T> dst(len, mk<T>(B {9}));
                sd::partial_store(v, dst.begin(), static_cast<std::ptrdiff_t>(len));
                if (len >= static_cast<std::size_t>(N))
                {
                    sd::unchecked_store(v, dst);
                    sd::unchecked_store(v, dst.begin(), static_cast<std::ptrdiff_t>(len));
                }
                std::uint64_t acc {0};
                for (const auto& e : dst)
                {
                    acc = acc * 1099511628211ULL + static_cast<std::uint64_t>(static_cast<B>(e));
                }
                return acc;
            });
        }
    }
}

template <class T, int N>
void simd_float_ops(const std::string& name)
{
    using B = basis_of<T>;
    using V = sd::vec<T, N>;
    using bits_t = std::conditional_t<std::is_same_v<B, float>, std::uint32_t, std::uint64_t>;
    std::vector<B> ev {};
    for (const auto bits : sn::edges::float_edges<B>)
    {
        ev.push_back(std::bit_cast<B>(static_cast<bits_t>(bits)));
    }
    for (const double v : {1.5, -2.25, 1e10, 3.0})
    {
        ev.push_back(static_cast<B>(v));
    }
    const std::size_t m {ev.size()};
    for (std::size_t i {0}; i < m; ++i)
    {
        for (std::size_t j {0}; j < m; ++j)
        {
            for (int shape {0}; shape < 2; ++shape)
            {
                const V a {vec_of<T, N>(ev, i, shape == 0 ? 0U : 1U)};
                const V b {vec_of<T, N>(ev, j, shape == 0 ? 0U : 5U)};
                run(name + "/op", [&] { return a + b; });
                run(name + "/op", [&] { return a - b; });
                run(name + "/op", [&] { return a * b; });
                run(name + "/op", [&] { return a / b; });
                run(name + "/op", [&] { return a * b[0]; });
                run(name + "/ovf", [&] { return sd::overflowing_add(a, b); });
                run(name + "/ovf", [&] { return sd::overflowing_sub(a, b); });
                run(name + "/ovf", [&] { return sd::overflowing_mul(a, b); });
                run(name + "/ovf", [&] { return sd::overflowing_div(a, b); });
                run(name + "/cmp", [&] { return std::pair {a == b, a < b}; });
                run(name + "/cmp", [&] { return std::pair {a != b, a >= b}; });
                run(name + "/lane", [&] { return sd::min(a, b); });
                run(name + "/lane", [&] { return sd::max(a, b); });
                run(name + "/lane", [&] { return sd::select(a < b, a, b); });
            }
        }
    }
}

// ---------------------------------------------------------------- main

int main(int argc, char** argv)
{
    const std::string which {argc > 1 ? argv[1] : "all"};
    const auto want {[&which](const char* part) { return which == "all" || which == part; }};

    if (want("int"))
    {
#define SN_INT(T)                                              \
    int_ops<T>(#T, true);                                      \
    int_ops<sat_##T>("sat_" #T, false);                        \
    int_ops<basic_##T<fb>>("fb_" #T, false)
        SN_INT(u8); SN_INT(u16); SN_INT(u32); SN_INT(u64); SN_INT(u128);
        SN_INT(i8); SN_INT(i16); SN_INT(i32); SN_INT(i64); SN_INT(i128);
#undef SN_INT
        int_ops<sat_u32>("sat_u32+", true);
        int_ops<basic_u64<fb>>("fb_u64+", true);
        int_ops<sat_u128>("sat_u128+", true);
    }
    if (want("float"))
    {
        float_ops<f32>("f32", true);
        float_ops<f64>("f64", true);
        float_ops<sat_f32>("sat_f32", true);
        float_ops<sat_f64>("sat_f64", true);
        float_ops<basic_f32<fb>>("fb_f32", false);
        float_ops<basic_f64<fb>>("fb_f64", true);
    }
    if (want("bounded"))
    {
        bounded_ops<bounded_uint<10U, 200U>, std::uint8_t>("bu_10_200", {10, 11, 14, 15, 20, 99, 100, 101, 127, 128, 199, 200}, true);
        bounded_ops<bounded_uint<0U, 255U>, std::uint8_t>("bu_0_255", {0, 1, 2, 15, 16, 17, 127, 128, 254, 255}, true);
        bounded_ops<bounded_uint<1000U, 65535U>, std::uint16_t>("bu_1000_65535", {1000, 1001, 4096, 32767, 32768, 65534, 65535}, true);
        bounded_ops<bounded_uint<5U, 4294967290U>, std::uint32_t>("bu_5_big", {5U, 6U, 65535U, 65536U, 65537U, 2147483648U, 4294967289U, 4294967290U}, true);
        bounded_ops<bounded_int<-100, 100>, std::int8_t>("bi_100", {-100, -99, -50, -10, -1, 0, 1, 2, 10, 50, 99, 100}, true);
        bounded_ops<bounded_int<-128, 127>, std::int8_t>("bi_i8", {-128, -127, -64, -2, -1, 0, 1, 2, 63, 64, 126, 127}, true);
        bounded_ops<bounded_int<-2000000000, 2000000000>, std::int32_t>("bi_2e9", {-2000000000, -1999999999, -65536, -1, 0, 1, 46341, 1000000000, 2000000000}, true);
#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
        bounded_ops<bounded_float<-1.0, 1.0>, double>("bf_unit", {-1.0, -0.75, -0.5, -1e-300, -0.0, 0.0, 4.9e-324, 0.25, 0.5, 1.0}, false);
        bounded_ops<bounded_float<1.0f, 100.0f>, float>("bf_f", {1.0f, 1.5f, 2.0f, 9.5f, 10.0f, 50.0f, 99.5f, 100.0f}, false);
        bounded_ops<bounded_float<-1.7e308, 1.7e308>, double>("bf_big", {-1.7e308, -1.5e308, -1e154, -1.0, 0.0, 1e-310, 2.0, 1e154, 1.5e308, 1.7e308}, false);
#endif
    }
    if (want("simd"))
    {
#define SN_SIMD(T, N)                                               \
    simd_int_ops<T, N>("v" #N "_" #T);                              \
    simd_int_ops<sat_##T, N>("v" #N "_sat_" #T);                    \
    simd_int_ops<basic_##T<fb>, N>("v" #N "_fb_" #T)
        SN_SIMD(u8, 4); SN_SIMD(u16, 4); SN_SIMD(u32, 4); SN_SIMD(u64, 4);
        SN_SIMD(i8, 4); SN_SIMD(i16, 4); SN_SIMD(i32, 4); SN_SIMD(i64, 4);
        SN_SIMD(u16, 3); SN_SIMD(i64, 5); SN_SIMD(u8, 16);
#undef SN_SIMD
        simd_float_ops<f32, 4>("v4_f32");
        simd_float_ops<f64, 4>("v4_f64");
        simd_float_ops<sat_f32, 4>("v4_sat_f32");
        simd_float_ops<sat_f64, 3>("v3_sat_f64");
        simd_float_ops<basic_f32<fb>, 4>("v4_fb_f32");
        simd_float_ops<basic_f64<fb>, 4>("v4_fb_f64");
    }

    std::uint64_t total {0};
    for (const auto& [k, s] : g_sinks)
    {
        std::printf("%-24s n %9llu exc %8llu h %016llx\n", k.c_str(), static_cast<unsigned long long>(s.n),
                    static_cast<unsigned long long>(s.exc), static_cast<unsigned long long>(s.h));
        total += s.n;
    }
    std::printf("TOTAL %llu\n", static_cast<unsigned long long>(total));
    return 0;
}
