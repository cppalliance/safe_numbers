#include <boost/safe_numbers.hpp>
#include <stdexcept>
using namespace boost::safe_numbers;

// Constant zero divisor: documented as a build error when the checks are on.
extern "C" int plugin_const()
{
    try
    {
        return static_cast<int>(static_cast<std::uint32_t>(u32 {10U} / u32 {0U}));
    }
    catch (const std::domain_error&)
    {
        return -1;
    }
}

// Runtime operands (see L05-F2-01).
extern "C" int plugin_ratio(int num, int den)
{
    const i32 n {num};
    const i32 d {den};
    try
    {
        if (d == i32 {0})
        {
            return static_cast<int>(static_cast<std::int32_t>(n / d)) + 1000;
        }
        return static_cast<int>(static_cast<std::int32_t>(n / d));
    }
    catch (const std::domain_error&)
    {
        return -1;
    }
}
