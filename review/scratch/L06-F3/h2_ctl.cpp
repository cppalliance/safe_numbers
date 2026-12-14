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
    try
    {
        const b64 five {sn::opaque(std::int64_t {5})};
        std::printf("constructed, raw=%lld\n", static_cast<long long>(static_cast<std::int64_t>(five)));
        std::printf("double: %g\n", static_cast<double>(five));
        std::printf("int32: %d\n", static_cast<std::int32_t>(five));
#ifdef WITH_FLOAT
        std::printf("float: %g\n", static_cast<double>(static_cast<float>(five)));
#endif
    }
    catch (const std::exception& e)
    {
        std::printf("threw %s\n", e.what());
    }
    return 0;
}
