#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;
using b64 = bounded_int<-5000000000LL, 5000000000LL>;

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    for (const std::int64_t x : {std::int64_t {5}, std::int64_t {0}, std::int64_t {-1}, std::int64_t {4999999999LL}})
    {
        try
        {
            std::printf("constructing b64{%lld}\n", static_cast<long long>(x));
            const b64 v {sn::opaque(x)};
            std::printf("converting\n");
            const auto r {static_cast<float>(v)};
            std::printf("static_cast<float>(b64{%lld}) returned %g\n", static_cast<long long>(x), static_cast<double>(r));
        }
        catch (const std::exception& e)
        {
            std::printf("static_cast<float>(b64{%lld}) threw: %s\n", static_cast<long long>(x), e.what());
        }
    }
    return 0;
}
