// Probe: from_chars into bounded targets (integer and float), sat/handler float forms
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <typeinfo>

using namespace boost::safe_numbers;

const char* en(std::errc e)
{
    return e == std::errc {} ? "ok" : e == std::errc::invalid_argument ? "invalid_argument" : e == std::errc::result_out_of_range ? "result_out_of_range" : "other";
}

template <class T, class B>
void pi(const char* tn, const char* text, B init)
{
    T v {init};
    try
    {
        const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v)};
        std::printf("%-28s \"%s\": ec=%s ptr=%td value=%lld\n", tn, text, en(r.ec), r.ptr - text, static_cast<long long>(static_cast<B>(v)));
    }
    catch (const std::exception& e)
    {
        std::printf("%-28s \"%s\": THROW %s (value=%lld)\n", tn, text, e.what(), static_cast<long long>(static_cast<B>(v)));
    }
}

template <class T, class B>
void pf(const char* tn, const char* text, B init)
{
    T v {init};
    try
    {
        const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v)};
        std::printf("%-28s \"%s\": ec=%s ptr=%td value=%g\n", tn, text, en(r.ec), r.ptr - text, static_cast<double>(static_cast<B>(v)));
    }
    catch (const std::exception& e)
    {
        std::printf("%-28s \"%s\": THROW %s (value=%g)\n", tn, text, e.what(), static_cast<double>(static_cast<B>(v)));
    }
}

int main()
{
    for (const char* t : {"15", "25", "5", "300", "abc", "", "-5", "0"})
    {
        pi<bounded_uint<10U, 20U>, std::uint8_t>("bounded_uint<10,20>", t, 17);
        pi<bounded_uint<0U, 20U>, std::uint8_t>("bounded_uint<0,20>", t, 17);
        pi<bounded_int<-20, -10>, std::int8_t>("bounded_int<-20,-10>", t, -17);
    }
    for (const char* t : {"1.5", "2.5", "0.5", "abc", "1e400", "nan", "inf", "-inf", "1e-400"})
    {
        pf<bounded_float<1.0, 2.0>, double>("bounded_float<1.0,2.0>", t, 1.25);
        pf<bounded_float<-1.0, 2.0>, double>("bounded_float<-1.0,2.0>", t, 1.25);
        pf<bounded_float<1.0f, 2.0f>, float>("bounded_float<1.0f,2.0f>", t, 1.25f);
        pf<sat_f64, double>("sat_f64", t, 1.25);
    }
    return 0;
}
