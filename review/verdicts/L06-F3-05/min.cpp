// L06-F3-05, validator's minimized reproducer. Public library headers and the standard library only.
//
//   min ops      in-process checks of the public bounded operators (no noexcept frame involved)
//   min <1..12>  one real call per process, with a literal expected value
//
// Exit 0: the contract holds for that case. Exit 1: VIOLATION. A std::terminate is reported by
// the handler below and ends in abort(), so the shell sees status 134.
// With -DCE_CONTROL or -DCE_PROBE the TU also holds a constant-evaluation check.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <utility>

using namespace boost::safe_numbers;

using b10 = bounded_uint<10U, 100U>; // 0 and 1 are outside the domain
using b1 = bounded_uint<1U, 100U>;   // 0 is outside the domain
using b0 = bounded_uint<0U, 100U>;   // control: every intermediate is inside the domain

#ifdef CE_CONTROL
constexpr auto ce_control {div_ceil(b0{std::uint8_t{7}}, b0{std::uint8_t{2}})};
static_assert(static_cast<std::uint8_t>(ce_control) == 4);
#endif

#ifdef CE_PROBE
// ceil(100 / 10) == 10, inside [10, 100]: this must be a constant expression with the value 10.
constexpr auto ce_probe {div_ceil(b10{std::uint8_t{100}}, b10{std::uint8_t{10}})};
static_assert(static_cast<std::uint8_t>(ce_probe) == 10);
#endif

// A value the optimizer cannot fold (gcc-ca rejects a constant erroring operand at build time).
static auto rt(const unsigned v) -> std::uint8_t
{
    volatile unsigned x {v};
    return static_cast<std::uint8_t>(x);
}

template <class B>
auto raw(const B v) -> unsigned
{
    return static_cast<unsigned>(static_cast<std::uint8_t>(v));
}

[[noreturn]] static void on_terminate()
{
    try
    {
        if (const auto p {std::current_exception()})
        {
            std::rethrow_exception(p);
        }
        std::printf("VIOLATION: std::terminate was called with no exception in flight\n");
    }
    catch (const std::domain_error& e)
    {
        std::printf("VIOLATION: std::terminate was called; in flight: std::domain_error \"%s\"\n", e.what());
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: std::terminate was called; in flight: \"%s\"\n", e.what());
    }
    catch (...)
    {
        std::printf("VIOLATION: std::terminate was called; in flight: unknown exception\n");
    }
    std::fflush(stdout);
    std::abort();
}

// The exact result is inside the domain: the call must return it.
template <class F>
auto expect_value(const char* call, F f, const unsigned want) -> int
{
    try
    {
        const unsigned got {f()};
        if (got == want)
        {
            std::printf("ok: %s returned %u\n", call, got);
            return 0;
        }
        std::printf("VIOLATION: %s returned %u, expected %u\n", call, got, want);
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: %s threw \"%s\"; the exact result %u is inside the domain\n", call, e.what(), want);
    }
    return 1;
}

// The result cannot be returned: an exception must reach the caller.
template <class F>
auto expect_error(const char* call, F f) -> int
{
    try
    {
        const unsigned got {f()};
        std::printf("VIOLATION: %s returned %u; an error is due\n", call, got);
        return 1;
    }
    catch (const std::exception& e)
    {
        std::printf("ok: %s reported an error to the caller: \"%s\"\n", call, e.what());
    }
    return 0;
}

// Premise check: the public operator or constructor throws std::domain_error, as C.BOUNDED.DIV.1
// and C.BOUNDED.CTOR.1 document. Returns 0 when it does.
template <class F>
auto premise_throws(const char* expr, F f) -> int
{
    try
    {
        const unsigned got {f()};
        std::printf("premise FAILS: %s returned %u\n", expr, got);
    }
    catch (const std::domain_error& e)
    {
        std::printf("premise holds: %s throws std::domain_error \"%s\"\n", expr, e.what());
        return 0;
    }
    catch (const std::exception& e)
    {
        std::printf("premise FAILS: %s threw another type: \"%s\"\n", expr, e.what());
    }
    return 2;
}

template <class F>
auto premise_value(const char* expr, F f, const unsigned want) -> int
{
    try
    {
        const unsigned got {f()};
        if (got == want)
        {
            std::printf("premise holds: %s == %u\n", expr, got);
            return 0;
        }
        std::printf("premise FAILS: %s == %u, expected %u\n", expr, got, want);
    }
    catch (const std::exception& e)
    {
        std::printf("premise FAILS: %s threw \"%s\"\n", expr, e.what());
    }
    return 2;
}

// The operations div_ceil performs on T, done here through the public operators in a try block.
static auto ops() -> int
{
    auto bad {0};

    std::printf("noexcept(div_ceil) = %d, noexcept(next_multiple_of) = %d, noexcept(abs_diff) = %d\n",
                static_cast<int>(noexcept(div_ceil(std::declval<b10>(), std::declval<b10>()))),
                static_cast<int>(noexcept(next_multiple_of(std::declval<b10>(), std::declval<b10>()))),
                static_cast<int>(noexcept(abs_diff(std::declval<b10>(), std::declval<b10>()))));

    // Operands and exact results of cases 1 to 4 are objects of the type.
    bad |= premise_value("b10{10}", [] { return raw(b10{rt(10U)}); }, 10U);
    bad |= premise_value("b10{50}", [] { return raw(b10{rt(50U)}); }, 50U);
    bad |= premise_value("b10{60}", [] { return raw(b10{rt(60U)}); }, 60U);
    bad |= premise_value("b10{100} / b10{10}", [] { return raw(b10{rt(100U)} / b10{rt(10U)}); }, 10U);

    // The intermediates are not.
    bad |= premise_throws("b10{100} % b10{10} (remainder 0)", [] { return raw(b10{rt(100U)} % b10{rt(10U)}); });
    bad |= premise_throws("b10{95} / b10{10} (quotient 9)", [] { return raw(b10{rt(95U)} / b10{rt(10U)}); });
    bad |= premise_throws("b10{50} / b10{10} (quotient 5)", [] { return raw(b10{rt(50U)} / b10{rt(10U)}); });
    bad |= premise_throws("static_cast<b10>(0)", [] { return raw(static_cast<b10>(0)); });
    bad |= premise_throws("b10{std::uint8_t{1}}", [] { return raw(b10{rt(1U)}); });
    bad |= premise_throws("static_cast<b1>(0)", [] { return raw(static_cast<b1>(0)); });

    // For b1 the documented expressions of div_ceil(7, 2) are all inside the domain.
    bad |= premise_value("b1{7} / b1{2}", [] { return raw(b1{rt(7U)} / b1{rt(2U)}); }, 3U);
    bad |= premise_value("b1{7} % b1{2}", [] { return raw(b1{rt(7U)} % b1{rt(2U)}); }, 1U);
    bad |= premise_value("b1{7} / b1{2} + b1{1}", [] { return raw(b1{rt(7U)} / b1{rt(2U)} + b1{rt(1U)}); }, 4U);

    return bad;
}

int main(const int argc, char** argv)
{
    std::set_terminate(on_terminate);

    if (argc != 2)
    {
        std::printf("usage: min ops | min <1..12>\n");
        return 2;
    }
    if (std::strcmp(argv[1], "ops") == 0)
    {
        return ops();
    }

    switch (std::atoi(argv[1]))
    {
        // Controls.
        case 1:
            return expect_value("div_ceil(b0{7}, b0{2})", [] { return raw(div_ceil(b0{rt(7U)}, b0{rt(2U)})); }, 4U);
        case 2:
            return expect_value("next_multiple_of(b0{55}, b0{10})", [] { return raw(next_multiple_of(b0{rt(55U)}, b0{rt(10U)})); }, 60U);
        case 3:
            return expect_value("abs_diff(b10{80}, b10{20})", [] { return raw(abs_diff(b10{rt(80U)}, b10{rt(20U)})); }, 60U);

        // Exact result inside [Min, Max]: ceil(100/10) = 10, ceil(95/10) = 10, 50, 60, ceil(7/2) = 4, 8.
        case 4:
            return expect_value("div_ceil(b10{100}, b10{10})", [] { return raw(div_ceil(b10{rt(100U)}, b10{rt(10U)})); }, 10U);
        case 5:
            return expect_value("div_ceil(b10{95}, b10{10})", [] { return raw(div_ceil(b10{rt(95U)}, b10{rt(10U)})); }, 10U);
        case 6:
            return expect_value("next_multiple_of(b10{50}, b10{10})", [] { return raw(next_multiple_of(b10{rt(50U)}, b10{rt(10U)})); }, 50U);
        case 7:
            return expect_value("next_multiple_of(b10{55}, b10{10})", [] { return raw(next_multiple_of(b10{rt(55U)}, b10{rt(10U)})); }, 60U);
        case 8:
            return expect_value("div_ceil(b1{7}, b1{2})", [] { return raw(div_ceil(b1{rt(7U)}, b1{rt(2U)})); }, 4U);
        case 9:
            return expect_value("next_multiple_of(b1{7}, b1{2})", [] { return raw(next_multiple_of(b1{rt(7U)}, b1{rt(2U)})); }, 8U);

        // No returnable result: divisor 0; 120 > Max; 5 < Min.
        case 10:
            return expect_error("div_ceil(b0{7}, b0{0})", [] { return raw(div_ceil(b0{rt(7U)}, b0{rt(0U)})); });
        case 11:
            return expect_error("next_multiple_of(b0{95}, b0{30})", [] { return raw(next_multiple_of(b0{rt(95U)}, b0{rt(30U)})); });
        case 12:
            return expect_error("abs_diff(b10{50}, b10{45})", [] { return raw(abs_diff(b10{rt(50U)}, b10{rt(45U)})); });

        default:
            std::printf("usage: min ops | min <1..12>\n");
            return 2;
    }
}
