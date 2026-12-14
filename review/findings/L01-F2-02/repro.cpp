// L01-F2-02: operator>> into a bounded target throws std::domain_error on invalid text
// instead of only setting the fail bit (C.IO.IN.4 item 4, C.IO.IN.3).
// Every text here is non-empty and starts with a non-space character, so the standard
// extractor's sentry succeeds and the extractor itself writes its argument.
// Exit 0: contract holds; 1: an exception left operator>> for invalid text.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <cstdint>
#include <exception>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

namespace {

int violations {0};

template <typename U>
struct outcome
{
    bool threw {false};
    bool domain {false};
    std::string what {};
    bool fail {false};
    U raw {};
    std::string value {};
};

// T: bounded target. U: its underlying builtin type.
template <typename T, typename U>
auto extract(const char* text, const U init) -> outcome<U>
{
    outcome<U> o {};
    T v {init};
    std::istringstream is {text};

    try
    {
        is >> v;
    }
    catch (const std::domain_error& e)
    {
        o.threw = true;
        o.domain = true;
        o.what = e.what();
    }
    catch (const std::exception& e)
    {
        o.threw = true;
        o.what = e.what();
    }

    o.fail = is.fail();
    o.raw = static_cast<U>(v);
    o.value = std::to_string(o.raw);
    return o;
}

// Invalid text: the fail bit must be set, nothing may be thrown, the target stays in [lo, hi]
template <typename T, typename U>
void invalid_row(const char* tname, const char* text, const U init, const U lo, const U hi)
{
    const auto o {extract<T, U>(text, init)};

    if (o.threw)
    {
        ++violations;
        std::printf("VIOLATION: %s >> \"%s\": threw %s(\"%s\"), expected the fail bit and no exception (fail bit %s, target %s)\n",
                    tname, text, o.domain ? "std::domain_error" : "an exception", o.what.c_str(), o.fail ? "set" : "clear", o.value.c_str());
    }
    else if (!o.fail)
    {
        ++violations;
        std::printf("VIOLATION: %s >> \"%s\": fail bit clear, target %s\n", tname, text, o.value.c_str());
    }
    else if (!(o.raw >= lo && o.raw <= hi))
    {
        ++violations;
        std::printf("VIOLATION: %s >> \"%s\": target %s is outside its bounds\n", tname, text, o.value.c_str());
    }
    else
    {
        std::printf("ok:        %s >> \"%s\": fail bit set, no exception, target %s\n", tname, text, o.value.c_str());
    }
}

// Controls, not counted: what the same operator does for other inputs
template <typename T, typename U>
void control_row(const char* tname, const char* text, const U init)
{
    const auto o {extract<T, U>(text, init)};

    if (o.threw)
    {
        std::printf("control:   %s >> \"%s\": threw %s(\"%s\"), fail bit %s, target %s\n",
                    tname, text, o.domain ? "std::domain_error" : "an exception", o.what.c_str(), o.fail ? "set" : "clear", o.value.c_str());
    }
    else
    {
        std::printf("control:   %s >> \"%s\": no exception, fail bit %s, target %s\n", tname, text, o.fail ? "set" : "clear", o.value.c_str());
    }
}

} // namespace

int main()
{
    using u_10_20 = bounded_uint<10U, 20U>;
    using u_0_20 = bounded_uint<0U, 20U>;
    using u_1000_5000 = bounded_uint<1000U, 5000U>;
    using u_1e5_2e5 = bounded_uint<100000U, 200000U>;
    using u_5e9_6e9 = bounded_uint<5000000000ULL, 6000000000ULL>;
    using i_10_20 = bounded_int<10, 20>;
    using i_m20_m10 = bounded_int<-20, -10>;
    using i_1000_5000 = bounded_int<1000, 5000>;
    using i_m5_5 = bounded_int<-5, 5>;
    using f_1_2 = bounded_float<1.0, 2.0>;
    using ff_1_2 = bounded_float<1.0f, 2.0f>;
    using f_m1_2 = bounded_float<-1.0, 2.0>;

    // Controls
    control_row<u_10_20>("bounded_uint<10U, 20U>", "15", std::uint8_t {12});
    control_row<u_10_20>("bounded_uint<10U, 20U>", "25", std::uint8_t {12});     // out of [Min, Max]: the throw is in contract
    control_row<u_0_20>("bounded_uint<0U, 20U>", "abc", std::uint8_t {12});      // 0 inside the bounds
    control_row<i_m5_5>("bounded_int<-5, 5>", "abc", std::int8_t {3});           // 0 inside the bounds
    control_row<f_m1_2>("bounded_float<-1.0, 2.0>", "abc", 1.25);                // 0 inside the bounds

    // Invalid text, 0 outside the bounds
    invalid_row<u_10_20>("bounded_uint<10U, 20U>", "abc", std::uint8_t {12}, std::uint8_t {10}, std::uint8_t {20});
    invalid_row<u_10_20>("bounded_uint<10U, 20U>", "x15", std::uint8_t {12}, std::uint8_t {10}, std::uint8_t {20});
    invalid_row<u_10_20>("bounded_uint<10U, 20U>", ".", std::uint8_t {12}, std::uint8_t {10}, std::uint8_t {20});
    invalid_row<u_1000_5000>("bounded_uint<1000U, 5000U>", "abc", std::uint16_t {1500}, std::uint16_t {1000}, std::uint16_t {5000});
    invalid_row<u_1e5_2e5>("bounded_uint<100000U, 200000U>", "abc", std::uint32_t {150000}, std::uint32_t {100000}, std::uint32_t {200000});
    invalid_row<u_5e9_6e9>("bounded_uint<5000000000ULL, 6000000000ULL>", "abc", std::uint64_t {5500000000ULL}, std::uint64_t {5000000000ULL}, std::uint64_t {6000000000ULL});
    invalid_row<i_10_20>("bounded_int<10, 20>", "abc", std::int8_t {12}, std::int8_t {10}, std::int8_t {20});
    invalid_row<i_m20_m10>("bounded_int<-20, -10>", "abc", std::int8_t {-12}, std::int8_t {-20}, std::int8_t {-10});
    invalid_row<i_m20_m10>("bounded_int<-20, -10>", "-x", std::int8_t {-12}, std::int8_t {-20}, std::int8_t {-10});
    invalid_row<i_1000_5000>("bounded_int<1000, 5000>", "abc", std::int16_t {1500}, std::int16_t {1000}, std::int16_t {5000});
    invalid_row<f_1_2>("bounded_float<1.0, 2.0>", "abc", 1.25, 1.0, 2.0);
    invalid_row<f_1_2>("bounded_float<1.0, 2.0>", "x1.5", 1.25, 1.0, 2.0);
    invalid_row<ff_1_2>("bounded_float<1.0f, 2.0f>", "abc", 1.25F, 1.0F, 2.0F);

    if (violations != 0)
    {
        std::printf("%d violation(s) of C.IO.IN.4 item (4)\n", violations);
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
