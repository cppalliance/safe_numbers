// Probe: operator>> into bounded targets, invalid (non-empty) text. Expect fail bit, no throw.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <sstream>
#include <string>
#include <typeinfo>
#include <stdexcept>

using namespace boost::safe_numbers;

template <typename T, typename U>
void row(const char* tname, const char* text, U init)
{
    T v {init};
    std::istringstream is {text};
    try
    {
        is >> v;
        std::printf("%-28s \"%s\": fail=%d eof=%d bad=%d value=%s\n", tname, text, (int)is.fail(), (int)is.eof(), (int)is.bad(),
                    std::to_string(static_cast<U>(v)).c_str());
    }
    catch (const std::exception& e)
    {
        std::printf("%-28s \"%s\": THROWS %s: %s (value=%s, fail=%d eof=%d)\n", tname, text, typeid(e).name(), e.what(),
                    std::to_string(static_cast<U>(v)).c_str(), (int)is.fail(), (int)is.eof());
    }
}

int main()
{
    using u1020 = bounded_uint<10U, 20U>;
    using u020 = bounded_uint<0U, 20U>;
    using u16b = bounded_uint<1000U, 5000U>;
    using u32b = bounded_uint<100000U, 200000U>;
    using u64b = bounded_uint<5000000000ULL, 6000000000ULL>;
    using ib = bounded_int<10, 20>;
    using ibn = bounded_int<-20, -10>;
    using ib0 = bounded_int<-5, 5>;
    using ib16 = bounded_int<1000, 5000>;
    using fb = bounded_float<1.0, 2.0>;
    using fbf = bounded_float<1.0f, 2.0f>;
    using fb0 = bounded_float<-1.0, 2.0>;

    for (const char* t : {"15", " 15", "abc", "x15", ".", "+", "25", "5", "99999999999999999999999", "15abc"})
    {
        row<u1020>("bounded_uint<10,20>", t, std::uint8_t {12});
    }
    for (const char* t : {"abc", "25"}) { row<u020>("bounded_uint<0,20>", t, std::uint8_t {12}); }
    for (const char* t : {"1500", "abc", "99999", "6000"}) { row<u16b>("bounded_uint<1000,5000>", t, std::uint16_t {1500}); }
    for (const char* t : {"150000", "abc", "99999999999", "5"}) { row<u32b>("bounded_uint<1e5,2e5>", t, std::uint32_t {150000}); }
    for (const char* t : {"5500000000", "abc", "99999999999999999999999"}) { row<u64b>("bounded_uint<5e9,6e9>", t, std::uint64_t {5500000000ULL}); }
    for (const char* t : {"15", "abc", "-", "-abc", "25", "999999"}) { row<ib>("bounded_int<10,20>", t, std::int8_t {12}); }
    for (const char* t : {"-15", "abc", "-", "15"}) { row<ibn>("bounded_int<-20,-10>", t, std::int8_t {-12}); }
    for (const char* t : {"abc", "6"}) { row<ib0>("bounded_int<-5,5>", t, std::int8_t {3}); }
    for (const char* t : {"1500", "abc", "99999"}) { row<ib16>("bounded_int<1000,5000>", t, std::int16_t {1500}); }
    for (const char* t : {"1.5", "abc", "x", "-", ".", "2.5", "1e400", "inf", "nan"}) { row<fb>("bounded_float<1.0,2.0>", t, 1.25); }
    for (const char* t : {"1.5", "abc", "1e39"}) { row<fbf>("bounded_float<1.0f,2.0f>", t, 1.25f); }
    for (const char* t : {"abc", "2.5", "1e400"}) { row<fb0>("bounded_float<-1.0,2.0>", t, 1.25); }
    return 0;
}
