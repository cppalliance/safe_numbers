// H2: bounded_int converts to floating targets; the narrowing range test casts FLT_MAX to the integer basis.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdint>
#include <stdexcept>

using namespace boost::safe_numbers;

using b64 = bounded_int<-5000000000LL, 5000000000LL>;
using b32 = bounded_int<-100000, 100000>;
using b8 = bounded_int<-100, 100>;

template <class To, class From>
void probe(const char* what, const From from)
{
    try
    {
        const auto r {static_cast<To>(from)};
        std::printf("%-40s -> %.17g\n", what, static_cast<double>(r));
    }
    catch (const std::exception& e)
    {
        std::printf("%-40s THREW %s\n", what, e.what());
    }
}

int main()
{
    probe<float>("float(b64{5})", b64 {sn::opaque(std::int64_t {5})});
    probe<float>("float(b64{-1})", b64 {sn::opaque(std::int64_t {-1})});
    probe<float>("float(b64{0})", b64 {sn::opaque(std::int64_t {0})});
    probe<float>("float(b64{4999999999})", b64 {sn::opaque(std::int64_t {4999999999LL})});
    probe<double>("double(b64{-1})", b64 {sn::opaque(std::int64_t {-1})});
    probe<float>("float(b32{-1})", b32 {sn::opaque(std::int32_t {-1})});
    probe<float>("float(b8{-1})", b8 {sn::opaque(std::int8_t {-1})});
    probe<long double>("long double(b64{-1})", b64 {sn::opaque(std::int64_t {-1})});
    return 0;
}
