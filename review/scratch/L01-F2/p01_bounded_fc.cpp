// Probe: from_chars into bounded targets. Expect: error code, no throw, value unmodified (C.CHARCONV.FROM.4).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <string>
#include <typeinfo>
#include <exception>
#include <stdexcept>

using namespace boost::safe_numbers;

static const char* ec_name(std::errc e)
{
    if (e == std::errc {}) { return "ok"; }
    if (e == std::errc::invalid_argument) { return "invalid_argument"; }
    if (e == std::errc::result_out_of_range) { return "result_out_of_range"; }
    return "other";
}

template <typename T, typename U, typename... Extra>
void row(const char* tname, const char* text, U init, Extra... extra)
{
    T v {init};
    const auto len {std::strlen(text)};
    try
    {
        const auto r {boost::charconv::from_chars(text, text + len, v, extra...)};
        std::printf("%-28s \"%s\": ec=%s ptr=+%td value=%s\n", tname, text, ec_name(r.ec), r.ptr - text,
                    std::to_string(static_cast<U>(v)).c_str());
    }
    catch (const std::exception& e)
    {
        std::printf("%-28s \"%s\": THROWS %s: %s (value=%s)\n", tname, text, typeid(e).name(), e.what(),
                    std::to_string(static_cast<U>(v)).c_str());
    }
}

int main()
{
    using b1020 = bounded_uint<10U, 20U>;
    using b020 = bounded_uint<0U, 20U>;
    using bi = bounded_int<-5, 5>;
    using bi2 = bounded_int<10, 20>;
    using b16 = bounded_uint<1000U, 5000U>;
    using bf = bounded_float<1.0, 2.0>;
    using bf0 = bounded_float<-1.0, 2.0>;
    using bff = bounded_float<1.0f, 2.0f>;

    for (const char* t : {"15", "10", "20", "0015", "15abc", "25", "5", "0", "300", "99999999999", "abc", "", "-5", "+15", " 15"})
    {
        row<b1020>("bounded_uint<10,20>", t, std::uint8_t {12});
    }
    for (const char* t : {"15", "0", "20", "25", "21", "255", "256", "300", "abc", "", "-5"})
    {
        row<b020>("bounded_uint<0,20>", t, std::uint8_t {12});
    }
    for (const char* t : {"-5", "5", "0", "-6", "6", "127", "128", "-128", "-129", "abc", "", "-"})
    {
        row<bi>("bounded_int<-5,5>", t, std::int8_t {3});
    }
    for (const char* t : {"10", "20", "15", "9", "21", "abc", "", "-15", "0"})
    {
        row<bi2>("bounded_int<10,20>", t, std::int8_t {12});
    }
    for (const char* t : {"1000", "5000", "999", "5001", "65535", "65536", "abc", "f", "3e8"})
    {
        row<b16>("bounded_uint<1000,5000>", t, std::uint16_t {1500});
    }
    row<b16>("bounded_uint<1000,5000> b16", "3e8", std::uint16_t {1500}, 16);
    row<b16>("bounded_uint<1000,5000> b16", "3E8", std::uint16_t {1500}, 16);
    row<b16>("bounded_uint<1000,5000> b16", "3e7", std::uint16_t {1500}, 16);
    row<b16>("bounded_uint<1000,5000> b2", "1111101000", std::uint16_t {1500}, 2);
    row<b16>("bounded_uint<1000,5000> b36", "zz", std::uint16_t {1500}, 36);
    row<b16>("bounded_uint<1000,5000> b36", "rs", std::uint16_t {1500}, 36);
    for (const char* t : {"1.5", "1", "2", "1.0", "2.0", "2.5", "0.5", "abc", "", "1e400", "1e-400", "inf", "-inf", "nan", "1.5xyz", "0.15e1", "15e-1"})
    {
        row<bf>("bounded_float<1.0,2.0>", t, 1.25);
    }
    for (const char* t : {"1.5", "2.5", "-1.5", "abc", "1e400", "inf", "nan", "0"})
    {
        row<bf0>("bounded_float<-1.0,2.0>", t, 1.25);
    }
    for (const char* t : {"1.5", "2.5", "abc", "1e39", "1e400", "inf", "nan"})
    {
        row<bff>("bounded_float<1.0f,2.0f>", t, 1.25f);
    }
    return 0;
}
