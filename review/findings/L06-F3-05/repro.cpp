// L06-F3-05: div_ceil and next_multiple_of on a bounded_uint (C.UTIL.DIVCEIL.1; the page lists
// bounded_uint<Min, Max> among the supported types).
//
// The functions compute the quotient, the remainder and a 0/1 increment as values of the bounded
// type itself. When one of those intermediates lies outside [Min, Max] the bounded operator throws
// inside the noexcept function and the process ends in std::terminate, although the exact result
// is inside [Min, Max]. Each call runs in a forked child.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <string>

using namespace boost::safe_numbers;

using b10 = bounded_uint<10U, 100U>; // domain excludes 0 and 1
using b0 = bounded_uint<0U, 100U>;   // control domain

enum class fn
{
    div_ceil,
    next_multiple_of,
    abs_diff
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

template <class B>
auto run(const fn f, const unsigned a, const unsigned b) -> sn::child_result
{
    return sn::run_in_child([&]
    {
        const B x {sn::opaque(static_cast<std::uint8_t>(a))};
        const B y {sn::opaque(static_cast<std::uint8_t>(b))};
        const auto r {f == fn::div_ceil ? div_ceil(x, y) : f == fn::next_multiple_of ? next_multiple_of(x, y) : abs_diff(x, y)};
        std::printf("RETURNED %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
    });
}

// The exact result is inside the domain: the call must return it.
template <class B>
auto expect_value(const char* call, const fn f, const unsigned a, const unsigned b, const unsigned want) -> int
{
    const auto r {run<B>(f, a, b)};
    const auto out {one_line(r.out)};
    if (r.how == sn::child_end::returned && out == "RETURNED " + std::to_string(want))
    {
        std::printf("ok: %s returned %u\n", call, want);
        return 0;
    }
    std::printf("VIOLATION: %s: the exact result %u is inside the domain and must be returned; observed: %s [%s]\n", call, want,
                r.describe().c_str(), out.c_str());
    return 1;
}

// The result cannot be returned: an exception must reach the caller (no termination).
template <class B>
auto expect_error(const char* call, const fn f, const unsigned a, const unsigned b, const char* why) -> int
{
    const auto r {run<B>(f, a, b)};
    const auto out {one_line(r.out)};
    if (r.how == sn::child_end::threw)
    {
        std::printf("ok: %s reported an error to the caller\n", call);
        return 0;
    }
    std::printf("VIOLATION: %s: %s, so an error must reach the caller; observed: %s [%s]\n", call, why, r.describe().c_str(),
                out.c_str());
    return 1;
}

int main()
{
    auto bad {0};

    // Controls: a domain that contains every intermediate.
    bad |= expect_value<b0>("div_ceil(bounded_uint<0, 100>{7}, {2})", fn::div_ceil, 7U, 2U, 4U);
    bad |= expect_value<b0>("next_multiple_of(bounded_uint<0, 100>{55}, {10})", fn::next_multiple_of, 55U, 10U, 60U);
    bad |= expect_value<b10>("abs_diff(bounded_uint<10, 100>{80}, {20})", fn::abs_diff, 80U, 20U, 60U);
    if (bad != 0)
    {
        std::printf("setup problem: a control failed\n");
        return 2;
    }

    // 1. Exact result inside [10, 100]; an intermediate (remainder 0, increment, or quotient 9) is not.
    bad |= expect_value<b10>("div_ceil(bounded_uint<10, 100>{100}, {10})", fn::div_ceil, 100U, 10U, 10U);
    bad |= expect_value<b10>("div_ceil(bounded_uint<10, 100>{95}, {10})", fn::div_ceil, 95U, 10U, 10U);
    bad |= expect_value<b10>("next_multiple_of(bounded_uint<10, 100>{50}, {10})", fn::next_multiple_of, 50U, 10U, 50U);
    bad |= expect_value<b10>("next_multiple_of(bounded_uint<10, 100>{55}, {10})", fn::next_multiple_of, 55U, 10U, 60U);

    // 2. Results that cannot be returned must be reported, not end the process.
    bad |= expect_error<b0>("div_ceil(bounded_uint<0, 100>{7}, {0})", fn::div_ceil, 7U, 0U, "the divisor is 0");
    bad |= expect_error<b0>("next_multiple_of(bounded_uint<0, 100>{95}, {30})", fn::next_multiple_of, 95U, 30U, "the exact result 120 is above Max");
    bad |= expect_error<b10>("abs_diff(bounded_uint<10, 100>{50}, {45})", fn::abs_diff, 50U, 45U, "the exact result 5 is below Min");

    return bad;
}
