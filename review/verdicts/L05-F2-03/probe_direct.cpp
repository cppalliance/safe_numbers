// Probe: how does each compiler report a constant zero divisor with the macro on?
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

int const_div()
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

int main()
{
    std::printf("%d\n", const_div());
    return 0;
}
