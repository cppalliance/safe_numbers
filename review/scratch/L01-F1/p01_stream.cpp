// Probe: stream extraction of out-of-range and whitespace-prefixed negative text
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#include <sstream>
#include <string>
#include <cstdio>
#include <stdexcept>
#include <typeinfo>

using namespace boost::safe_numbers;
using big = boost::multiprecision::cpp_int;

template <class T>
std::string show(const T& v)
{
    std::ostringstream os;
    os << v;
    return os.str();
}

template <class T, class Init>
void probe(const char* tn, const std::string& text, Init init)
{
    std::istringstream is {text};
    T v {init};
    std::string outcome {};
    try
    {
        is >> v;
        outcome = std::string {"good="} + (is.good() ? "1" : "0") + " fail=" + (is.fail() ? "1" : "0") + " eof=" + (is.eof() ? "1" : "0");
    }
    catch (const std::exception& e)
    {
        outcome = std::string {"THROW "} + typeid(e).name() + ": " + e.what();
    }
    std::string rest {};
    is.clear();
    std::getline(is, rest);
    std::printf("%-22s text=\"%s\" -> value=%s  %s  rest=\"%s\"\n", tn, text.c_str(), show(v).c_str(), outcome.c_str(), rest.c_str());
}

struct h
{
    template <class T>
    constexpr auto on_error(error_kind, T fallback, const char*) const noexcept -> T { return fallback; }
};

int main()
{
    for (const char* t : {"300", "256", "255", "4294967295", "4294967296", "99999999999", " -5", "-5", "\t-5", "\n-5", " -0", "+5", " +5", "abc", ""})
    {
        probe<u8>("u8", t, std::uint8_t {7});
    }
    for (const char* t : {"200", "128", "127", "-128", "-129", "-200", "2147483647", "2147483648", "-2147483648", "-2147483649", "abc"})
    {
        probe<i8>("i8", t, std::int8_t {7});
    }
    for (const char* t : {" -5", "\t-5", "\n-5", "-5", " -0", "65536", " -65536", " -65535", "+5"})
    {
        probe<u16>("u16", t, std::uint16_t {7});
    }
    for (const char* t : {" -5", "\t-5", "\n-5", "-5", " -0", "4294967296", " -4294967295", " -4294967296"})
    {
        probe<u32>("u32", t, std::uint32_t {7});
    }
    for (const char* t : {" -5", "\t-5", "\n-5", "-5", " -0", "18446744073709551616", " -18446744073709551615", " -18446744073709551616"})
    {
        probe<u64>("u64", t, std::uint64_t {7});
    }
    for (const char* t : {" -5", "\t-5", "\n-5", "-5", " -0", "340282366920938463463374607431768211455", "340282366920938463463374607431768211456", "+5", " +5", "abc", "", "12abc"})
    {
        probe<u128>("u128", t, std::uint64_t {7});
    }
    for (const char* t : {" -5", "-5", "+5", "170141183460469231731687303715884105727", "170141183460469231731687303715884105728", "-170141183460469231731687303715884105728", "-170141183460469231731687303715884105729", "abc", "", "-", "12abc"})
    {
        probe<i128>("i128", t, std::int64_t {7});
    }
    for (const char* t : {"300", " -5", "\n-5"})
    {
        probe<sat_u8>("sat_u8", t, std::uint8_t {7});
        probe<strict_u8>("strict_u8", t, std::uint8_t {7});
        probe<basic_u8<h>>("basic_u8<h>", t, std::uint8_t {7});
        probe<sat_u32>("sat_u32", t, std::uint32_t {7});
        probe<strict_u32>("strict_u32", t, std::uint32_t {7});
        probe<basic_u32<h>>("basic_u32<h>", t, std::uint32_t {7});
    }
    for (const char* t : {"300", "456", "201", "200", " -5", " -100", " -156", "abc"})
    {
        probe<bounded_uint<0U, 200U>>("bounded_uint<0,200>", t, std::uint8_t {7});
        probe<bounded_uint<10U, 20U>>("bounded_uint<10,20>", t, std::uint8_t {17});
    }
    for (const char* t : {"300", "-300", "200", "-200", "266", "-246", "abc"})
    {
        probe<bounded_int<-100, 100>>("bounded_int<-100,100>", t, std::int8_t {7});
    }
    for (const char* t : {" -5", " -4294967295", " -4294967286"})
    {
        probe<bounded_uint<0U, 100000U>>("bounded_uint<0,100000>", t, std::uint32_t {7});
    }
    return 0;
}
