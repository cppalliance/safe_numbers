#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;
int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    try
    {
        const i64 five {sn::opaque(std::int64_t {5})};
        std::printf("float(i64{5}): %g\n", static_cast<double>(static_cast<float>(five)));
    }
    catch (const std::exception& e)
    {
        std::printf("threw %s\n", e.what());
    }
    return 0;
}
