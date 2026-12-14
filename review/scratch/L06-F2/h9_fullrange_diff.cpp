// H9: a bounded type whose domain is the whole basis range against the scalar basis type.
// C.BOUNDED.ARITH.2 (a): outside the basis range the bounded type throws "as the basis type throws".
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include <limits>

using namespace boost::safe_numbers;

struct outcome
{
    int kind {};      // 0 value, 1 overflow_error, 2 underflow_error, 3 domain_error, 4 other
    long long value {};
};

template <typename F>
auto observe(F f) -> outcome
{
    try
    {
        return {0, static_cast<long long>(f())};
    }
    catch (const std::overflow_error&) { return {1, 0}; }
    catch (const std::underflow_error&) { return {2, 0}; }
    catch (const std::domain_error&) { return {3, 0}; }
    catch (...) { return {4, 0}; }
}

static long long mismatches {0};
static long long cases {0};

void compare(const char* type, const char* op, long long a, long long b, outcome s, outcome t)
{
    ++cases;
    if (s.kind != t.kind || s.value != t.value)
    {
        if (++mismatches <= 40)
        {
            std::printf("MISMATCH %s %s a=%lld b=%lld scalar(kind=%d value=%lld) bounded(kind=%d value=%lld)\n",
                        type, op, a, b, s.kind, s.value, t.kind, t.value);
        }
    }
}

template <typename S, typename B, typename U>
void sweep(const char* name, const std::vector<long long>& vals)
{
    for (const auto av : vals)
    {
        for (const auto bv : vals)
        {
            const auto ra {sn::opaque(static_cast<U>(av))};
            const auto rb {sn::opaque(static_cast<U>(bv))};
            const S sa {ra};
            const S sb {rb};
            const B ba {ra};
            const B bb {rb};
            compare(name, "+", av, bv, observe([&] { return static_cast<U>(sa + sb); }), observe([&] { return static_cast<U>(ba + bb); }));
            compare(name, "-", av, bv, observe([&] { return static_cast<U>(sa - sb); }), observe([&] { return static_cast<U>(ba - bb); }));
            compare(name, "*", av, bv, observe([&] { return static_cast<U>(sa * sb); }), observe([&] { return static_cast<U>(ba * bb); }));
            compare(name, "/", av, bv, observe([&] { return static_cast<U>(sa / sb); }), observe([&] { return static_cast<U>(ba / bb); }));
            compare(name, "%", av, bv, observe([&] { return static_cast<U>(sa % sb); }), observe([&] { return static_cast<U>(ba % bb); }));
        }
        const auto ra {sn::opaque(static_cast<U>(av))};
        compare(name, "++", av, 0, observe([&] { auto t {S {ra}}; ++t; return static_cast<U>(t); }), observe([&] { auto t {B {ra}}; ++t; return static_cast<U>(t); }));
        compare(name, "--", av, 0, observe([&] { auto t {S {ra}}; --t; return static_cast<U>(t); }), observe([&] { auto t {B {ra}}; --t; return static_cast<U>(t); }));
        if constexpr (std::numeric_limits<U>::is_signed)
        {
            compare(name, "neg", av, 0, observe([&] { return static_cast<U>(-S {ra}); }), observe([&] { return static_cast<U>(-B {ra}); }));
        }
    }
}

template <typename U>
auto edges() -> std::vector<long long>
{
    std::vector<long long> v;
    const auto lo {static_cast<long long>(std::numeric_limits<U>::min())};
    const auto hi {static_cast<long long>(std::numeric_limits<U>::max())};
    if (sizeof(U) == 1)
    {
        for (auto i {lo}; i <= hi; ++i) { v.push_back(i); }
        return v;
    }
    const auto add {[&](long long x) { for (long long d {-3}; d <= 3; ++d) { const auto y {x + d}; if (y >= lo && y <= hi) { v.push_back(y); } } }};
    add(0); add(lo + 3); add(hi - 3); add(hi / 2); add(lo / 2);
    for (int s {1}; s < static_cast<int>(sizeof(U) * 8) - 1; ++s)
    {
        add(1LL << s);
        if (lo < 0) { add(-(1LL << s)); }
    }
    return v;
}

int main()
{
    sweep<u8, bounded_uint<0U, 255U>, std::uint8_t>("u8", edges<std::uint8_t>());
    sweep<i8, bounded_int<-128, 127>, std::int8_t>("i8", edges<std::int8_t>());
    sweep<u16, bounded_uint<0U, 65535U>, std::uint16_t>("u16", edges<std::uint16_t>());
    sweep<i16, bounded_int<-32768, 32767>, std::int16_t>("i16", edges<std::int16_t>());
    sweep<u32, bounded_uint<0U, 4294967295U>, std::uint32_t>("u32", edges<std::uint32_t>());
    sweep<i32, bounded_int<INT32_MIN, INT32_MAX>, std::int32_t>("i32", edges<std::int32_t>());
    sweep<i64, bounded_int<INT64_MIN, INT64_MAX>, std::int64_t>("i64", edges<std::int64_t>());
    std::printf("cases=%lld mismatches=%lld\n", cases, mismatches);
    return mismatches != 0 ? 1 : 0;
}
