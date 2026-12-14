// Non-constant operands whose value range makes the overflow status provable.
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdint>
#include <stdexcept>
#include "oracle/opaque.hpp"

using namespace boost::safe_numbers;

[[gnu::noinline]] int f_add(std::int8_t raw)
{
    if (raw >= 100)
    {
        try
        {
            const i8 y {i8 {raw} + i8 {100}};
            return static_cast<int>(static_cast<std::int8_t>(y));
        }
        catch (const std::overflow_error&)
        {
            return 1000;
        }
    }
    return -1;
}

int main()
{
    const auto v {sn::opaque(static_cast<std::int8_t>(120))};
    const auto r {f_add(v)};
    std::printf("%d\n", r);
    return r == 1000 ? 0 : 1;
}
