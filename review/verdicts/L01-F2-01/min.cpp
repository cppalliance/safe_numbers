// Validator minimization for L01-F2-01 (C.CHARCONV.FROM.4, C.CHARCONV.FROM.2).
// No harness headers. Each from_chars call is alone in its try block.
// Exit 0: contract holds; 1: an exception left from_chars or the code is wrong.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <system_error>

using namespace boost::safe_numbers;

namespace {

int violations {0};

struct outcome
{
    bool threw;
    bool is_domain_error;
    std::errc ec;
};

// Calls from_chars and records only whether it threw and which code it returned
template <typename T>
auto parse(const char* text, T& target) -> outcome
{
    try
    {
        const auto r {boost::charconv::from_chars(text, text + std::strlen(text), target)};
        return outcome {false, false, r.ec};
    }
    catch (const std::domain_error&)
    {
        return outcome {true, true, std::errc {}};
    }
    catch (...)
    {
        return outcome {true, false, std::errc {}};
    }
}

auto code(const std::errc e) -> const char*
{
    if (e == std::errc {})
    {
        return "ok";
    }
    if (e == std::errc::invalid_argument)
    {
        return "invalid_argument";
    }
    if (e == std::errc::result_out_of_range)
    {
        return "result_out_of_range";
    }
    return "other";
}

// any_code: only the absence of an exception is required
void check(const char* label, const outcome o, const std::errc expected, const bool any_code = false)
{
    if (o.threw)
    {
        ++violations;
        std::printf("VIOLATION: %s: threw %s, expected ec=%s and no exception\n",
                    label, o.is_domain_error ? "std::domain_error" : "another exception",
                    any_code ? "(any)" : code(expected));
    }
    else if (!any_code && o.ec != expected)
    {
        ++violations;
        std::printf("VIOLATION: %s: ec=%s, expected ec=%s\n", label, code(o.ec), code(expected));
    }
    else
    {
        std::printf("ok:        %s: ec=%s, no exception\n", label, code(o.ec));
    }
}

} // namespace

int main()
{
    // Reference: what std::from_chars does on the underlying type for the same text
    {
        unsigned char a {12};
        unsigned char b {12};
        unsigned char c {12};
        const auto ra {std::from_chars("25", "25" + 2, a)};
        const auto rb {std::from_chars("abc", "abc" + 3, b)};
        const auto rc {std::from_chars("300", "300" + 3, c)};
        std::printf("std::from_chars(unsigned char): \"25\" ec=%s v=%d; \"abc\" ec=%s v=%d; \"300\" ec=%s v=%d\n",
                    code(ra.ec), static_cast<int>(a), code(rb.ec), static_cast<int>(b), code(rc.ec), static_cast<int>(c));
        if (ra.ec != std::errc {} || a != 25 || rb.ec != std::errc::invalid_argument || b != 12 ||
            rc.ec != std::errc::result_out_of_range || c != 12)
        {
            std::printf("reference mismatch: the test premise is wrong\n");
            return 2;
        }
    }

    // Control: inside [0, 20]
    {
        bounded_uint<0U, 20U> v {std::uint8_t {12}};
        const auto o {parse("20", v)};
        check("bounded_uint<0U,20U> <- \"20\"", o, std::errc {});
        if (static_cast<std::uint8_t>(v) != 20)
        {
            std::printf("control failed: value is not 20\n");
            return 2;
        }
    }

    // FROM.4 (c): 25 fits std::uint8_t but lies outside [0, 20]
    {
        bounded_uint<0U, 20U> v {std::uint8_t {12}};
        const auto o {parse("25", v)};
        check("bounded_uint<0U,20U> <- \"25\"", o, std::errc::result_out_of_range);
    }

    // FROM.4 (c): signed, 6 fits std::int8_t but lies outside [-5, 5]
    {
        bounded_int<-5, 5> v {std::int8_t {3}};
        const auto o {parse("6", v)};
        check("bounded_int<-5,5> <- \"6\"", o, std::errc::result_out_of_range);
    }

    // FROM.4 (c): float, 2.5 lies outside [1.0, 2.0]
    {
        bounded_float<1.0, 2.0> v {1.25};
        const auto o {parse("2.5", v)};
        check("bounded_float<1.0,2.0> <- \"2.5\"", o, std::errc::result_out_of_range);
    }

    // FROM.2 and FROM.4 (c): 300 does not fit the underlying std::uint8_t
    {
        bounded_uint<10U, 20U> v {std::uint8_t {12}};
        const auto o {parse("300", v)};
        check("bounded_uint<10U,20U> <- \"300\"", o, std::errc::result_out_of_range);
    }

    // FROM.2 and FROM.4 (b): invalid text, 0 outside the bounds
    {
        bounded_uint<10U, 20U> v {std::uint8_t {12}};
        const auto o {parse("abc", v)};
        check("bounded_uint<10U,20U> <- \"abc\"", o, std::errc::invalid_argument);
    }
    {
        bounded_float<1.0, 2.0> v {1.25};
        const auto o {parse("abc", v)};
        check("bounded_float<1.0,2.0> <- \"abc\"", o, std::errc::invalid_argument);
    }

    // Same invalid text, 0 inside the bounds: shows the throw depends on the bounds
    {
        bounded_uint<0U, 20U> v {std::uint8_t {12}};
        const auto o {parse("abc", v)};
        check("bounded_uint<0U,20U> <- \"abc\"", o, std::errc::invalid_argument);
    }

    // FROM.4: "nan" must not throw; the code is not settled
    {
        bounded_float<-1.0, 2.0> v {1.25};
        const auto o {parse("nan", v)};
        check("bounded_float<-1.0,2.0> <- \"nan\"", o, std::errc {}, true);
    }

    if (violations != 0)
    {
        std::printf("%d violation(s)\n", violations);
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
