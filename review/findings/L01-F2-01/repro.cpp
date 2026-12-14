// L01-F2-01: from_chars into a bounded target throws std::domain_error instead of
// returning an error code (C.CHARCONV.FROM.4 (b), (c)).
// Exit 0: contract holds; 1: an exception left from_chars, or the error code is wrong.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <string>
#include <system_error>

using namespace boost::safe_numbers;

namespace {

int violations {0};

auto ec_name(const std::errc e) -> const char*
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

enum class want
{
    ok,            // success, value == parsed
    invalid,       // ec == invalid_argument, no exception
    out_of_range,  // ec == result_out_of_range, no exception
    no_throw       // any ec, no exception (code not settled by the contract)
};

auto want_name(const want w) -> const char*
{
    switch (w)
    {
        case want::ok:
            return "ok";
        case want::invalid:
            return "invalid_argument";
        case want::out_of_range:
            return "result_out_of_range";
        default:
            return "any code, no exception";
    }
}

// T: bounded target. U: its underlying builtin type. extra: base or chars_format.
template <typename T, typename U, typename... Extra>
void row(const char* tname, const char* text, const U init, const want expected, const Extra... extra)
{
    T v {init};
    const auto len {std::strlen(text)};

    try
    {
        const auto r {boost::charconv::from_chars(text, text + len, v, extra...)};
        const auto after {std::to_string(static_cast<U>(v))};

        bool code_ok {true};
        if (expected == want::ok)
        {
            code_ok = r.ec == std::errc {};
        }
        else if (expected == want::invalid)
        {
            code_ok = r.ec == std::errc::invalid_argument;
        }
        else if (expected == want::out_of_range)
        {
            code_ok = r.ec == std::errc::result_out_of_range;
        }

        if (!code_ok)
        {
            ++violations;
            std::printf("VIOLATION: %s <- \"%s\": ec=%s, expected %s\n", tname, text, ec_name(r.ec), want_name(expected));
        }
        else
        {
            std::printf("ok:        %s <- \"%s\": ec=%s, no exception, value=%s\n", tname, text, ec_name(r.ec), after.c_str());
        }

        // The overwrite of the target on a reported failure is HX-02 / L01-F1-06, not counted here
        if (r.ec != std::errc {} && static_cast<U>(v) != init)
        {
            std::printf("note:      %s <- \"%s\": target changed from %s to %s on failure (HX-02 / L01-F1-06)\n",
                        tname, text, std::to_string(init).c_str(), after.c_str());
        }
    }
    catch (const std::domain_error& e)
    {
        ++violations;
        std::printf("VIOLATION: %s <- \"%s\": from_chars threw std::domain_error(\"%s\"), expected %s\n",
                    tname, text, e.what(), want_name(expected));
    }
    catch (const std::exception& e)
    {
        ++violations;
        std::printf("VIOLATION: %s <- \"%s\": from_chars threw (\"%s\"), expected %s\n", tname, text, e.what(), want_name(expected));
    }
}

} // namespace

int main()
{
    using boost::charconv::chars_format;

    using u_0_20 = bounded_uint<0U, 20U>;
    using u_10_20 = bounded_uint<10U, 20U>;
    using u_1000_5000 = bounded_uint<1000U, 5000U>;
    using i_m5_5 = bounded_int<-5, 5>;
    using i_10_20 = bounded_int<10, 20>;
    using f_1_2 = bounded_float<1.0, 2.0>;
    using f_m1_2 = bounded_float<-1.0, 2.0>;
    using ff_1_2 = bounded_float<1.0f, 2.0f>;

    // Controls: text inside [Min, Max] succeeds
    row<u_0_20>("bounded_uint<0U, 20U>", "20", std::uint8_t {12}, want::ok);
    row<u_10_20>("bounded_uint<10U, 20U>", "10", std::uint8_t {12}, want::ok);
    row<i_m5_5>("bounded_int<-5, 5>", "-5", std::int8_t {3}, want::ok);
    row<f_1_2>("bounded_float<1.0, 2.0>", "1.5", 1.25, want::ok);

    // (c) a number outside [Min, Max] that fits the underlying type; 0 is inside the bounds,
    // so these rows do not depend on what is assigned after a failed underlying parse
    row<u_0_20>("bounded_uint<0U, 20U>", "25", std::uint8_t {12}, want::out_of_range);
    row<u_0_20>("bounded_uint<0U, 20U>", "255", std::uint8_t {12}, want::out_of_range);
    row<i_m5_5>("bounded_int<-5, 5>", "6", std::int8_t {3}, want::out_of_range);
    row<i_m5_5>("bounded_int<-5, 5>", "-6", std::int8_t {3}, want::out_of_range);
    row<f_m1_2>("bounded_float<-1.0, 2.0>", "2.5", 1.25, want::out_of_range);
    row<f_m1_2>("bounded_float<-1.0, 2.0>", "-1.5", 1.25, want::out_of_range);

    // (c) the same with bounds that exclude 0
    row<u_10_20>("bounded_uint<10U, 20U>", "25", std::uint8_t {12}, want::out_of_range);
    row<u_10_20>("bounded_uint<10U, 20U>", "5", std::uint8_t {12}, want::out_of_range);
    row<u_1000_5000>("bounded_uint<1000U, 5000U>", "5001", std::uint16_t {1500}, want::out_of_range);
    row<u_1000_5000>("bounded_uint<1000U, 5000U> base 16", "3e7", std::uint16_t {1500}, want::out_of_range, 16);
    row<f_1_2>("bounded_float<1.0, 2.0>", "2.5", 1.25, want::out_of_range);
    row<f_1_2>("bounded_float<1.0, 2.0>", "0.5", 1.25, want::out_of_range);
    row<ff_1_2>("bounded_float<1.0f, 2.0f>", "2.5", 1.25F, want::out_of_range);
    row<f_1_2>("bounded_float<1.0, 2.0> fixed", "2.5", 1.25, want::out_of_range, chars_format::fixed);

    // (c) a number that does not fit the underlying type either
    row<u_10_20>("bounded_uint<10U, 20U>", "300", std::uint8_t {12}, want::out_of_range);
    row<f_1_2>("bounded_float<1.0, 2.0>", "1e400", 1.25, want::out_of_range);

    // (b) invalid text
    row<u_10_20>("bounded_uint<10U, 20U>", "abc", std::uint8_t {12}, want::invalid);
    row<u_10_20>("bounded_uint<10U, 20U>", "", std::uint8_t {12}, want::invalid);
    row<i_10_20>("bounded_int<10, 20>", "abc", std::int8_t {12}, want::invalid);
    row<f_1_2>("bounded_float<1.0, 2.0>", "abc", 1.25, want::invalid);
    row<ff_1_2>("bounded_float<1.0f, 2.0f>", "abc", 1.25F, want::invalid);

    // The error code for these is not settled by the contract; "must not throw" is
    row<f_1_2>("bounded_float<1.0, 2.0>", "nan", 1.25, want::no_throw);
    row<f_m1_2>("bounded_float<-1.0, 2.0>", "nan", 1.25, want::no_throw);
    row<f_1_2>("bounded_float<1.0, 2.0>", "inf", 1.25, want::no_throw);

    if (violations != 0)
    {
        std::printf("%d violation(s) of C.CHARCONV.FROM.4\n", violations);
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
