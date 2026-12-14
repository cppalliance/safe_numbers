// L06-F3-03: bit_ceil and bit_floor on bounded_uint (C.BIT.CEIL.1, C.BOUNDED.INVARIANT.1).
//
// (c) When the smallest power of two >= x does not fit the underlying type, bit_ceil returns a
//     bounded object holding 0: a silent wrong value.
// (b) When the result fits the underlying type but lies outside [Min, Max], the checking
//     constructor throws inside a noexcept function and the process ends in std::terminate.
//
// Each call runs in a forked child. The contract asks for an error that reaches the caller:
// the child must end by throwing. Returning a value or dying from a signal is a violation.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/bit.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <string>

using namespace boost::safe_numbers;

enum class fn
{
    ceil,
    floor
};

static auto one_line(std::string s) -> std::string
{
    while (!s.empty() && s.back() == '\n')
    {
        s.pop_back();
    }
    for (auto& c : s)
    {
        if (c == '\n')
        {
            c = '|';
        }
    }
    return s;
}

// Runs bit_ceil or bit_floor on B{x} in a child. exact_result is the mathematical result as text.
// When must_report is true the result cannot be returned and an exception has to reach the caller.
template <class B, class U>
auto check(const char* call, const U x, const fn f, const char* exact_result, const bool must_report,
           const unsigned long long expected_value) -> int
{
    const auto r {sn::run_in_child([&]
    {
        const B b {sn::opaque(x)};
        const auto res {f == fn::ceil ? bit_ceil(b) : bit_floor(b)};
        std::printf("RETURNED %llu\n", static_cast<unsigned long long>(static_cast<U>(res)));
    })};

    const auto out {one_line(r.out)};

    if (must_report)
    {
        if (r.how == sn::child_end::threw)
        {
            std::printf("ok: %s reported an error to the caller\n", call);
            return 0;
        }
        std::printf("VIOLATION: %s: the exact result %s cannot be returned, so an error must reach the caller; "
                    "observed: %s [%s]\n", call, exact_result, r.describe().c_str(), out.c_str());
        return 1;
    }

    const auto want {"RETURNED " + std::to_string(expected_value)};
    if (r.how == sn::child_end::returned && out == want)
    {
        std::printf("ok: %s returned %s\n", call, exact_result);
        return 0;
    }
    std::printf("VIOLATION: %s: expected %s, observed: %s [%s]\n", call, exact_result, r.describe().c_str(), out.c_str());
    return 1;
}

int main()
{
    auto bad {0};

    // Controls: results inside the domain.
    bad |= check<bounded_uint<0U, 255U>, std::uint8_t>("bit_ceil(bounded_uint<0, 255>{100})", std::uint8_t {100}, fn::ceil, "128", false, 128ULL);
    bad |= check<bounded_uint<0U, 255U>, std::uint8_t>("bit_floor(bounded_uint<0, 255>{100})", std::uint8_t {100}, fn::floor, "64", false, 64ULL);

    // (c) The power of two does not fit the underlying type.
    bad |= check<bounded_uint<0U, 255U>, std::uint8_t>("bit_ceil(bounded_uint<0, 255>{200})", std::uint8_t {200}, fn::ceil, "256", true, 0ULL);
    bad |= check<bounded_uint<0U, 200U>, std::uint8_t>("bit_ceil(bounded_uint<0, 200>{150})", std::uint8_t {150}, fn::ceil, "256", true, 0ULL);
    bad |= check<bounded_uint<0U, 65535U>, std::uint16_t>("bit_ceil(bounded_uint<0, 65535>{40000})", std::uint16_t {40000}, fn::ceil, "65536", true, 0ULL);
    bad |= check<bounded_uint<0U, 4294967295U>, std::uint32_t>("bit_ceil(bounded_uint<0, 4294967295>{2147483649})", 2147483649U, fn::ceil, "4294967296", true, 0ULL);
    bad |= check<bounded_uint<0ULL, 18446744073709551615ULL>, std::uint64_t>("bit_ceil(bounded_uint<0, 18446744073709551615>{9223372036854775809})", 9223372036854775809ULL, fn::ceil, "18446744073709551616", true, 0ULL);

    // (b) The result fits the underlying type but lies outside [Min, Max].
    bad |= check<bounded_uint<0U, 50U>, std::uint8_t>("bit_ceil(bounded_uint<0, 50>{40})", std::uint8_t {40}, fn::ceil, "64", true, 0ULL);
    bad |= check<bounded_uint<0U, 100000U>, std::uint32_t>("bit_ceil(bounded_uint<0, 100000>{70000})", 70000U, fn::ceil, "131072", true, 0ULL);
    bad |= check<bounded_uint<10U, 20U>, std::uint8_t>("bit_floor(bounded_uint<10, 20>{12})", std::uint8_t {12}, fn::floor, "8", true, 0ULL);
    bad |= check<bounded_uint<1U, 255U>, std::uint8_t>("bit_ceil(bounded_uint<1, 255>{200})", std::uint8_t {200}, fn::ceil, "256", true, 0ULL);

    return bad;
}
