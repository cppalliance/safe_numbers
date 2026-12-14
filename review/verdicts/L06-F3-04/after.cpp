// L06-F3-04 probe: what later operations do with the infinity that the conversion stored.
// Informational; always exits 0.

#include <boost/safe_numbers.hpp>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace boost::safe_numbers;
constexpr float finf {std::numeric_limits<float>::infinity()};
int main()
{
    volatile double v {1e200};
    const bounded_float<0.0, 1e300> src {static_cast<double>(v)};
    const auto dst {static_cast<bounded_float<0.0f, finf>>(src)};
    std::cout << "stream: " << dst << "\n";
    std::cout << "compare dst > 1e30f: " << (dst > bounded_float<0.0f, finf>{1e30f}) << "\n";
    std::cout << "to float: " << static_cast<float>(dst) << "\n";
    try
    {
        const auto sum {dst + dst};
        std::cout << "dst + dst returned " << static_cast<float>(sum) << "\n";
    }
    catch (const std::overflow_error& e)
    {
        std::cout << "dst + dst threw overflow_error: " << e.what() << "\n";
    }
    catch (const std::exception& e)
    {
        std::cout << "dst + dst threw other: " << e.what() << "\n";
    }
    try
    {
        const bounded_float<0.0f, finf> one {1.0f};
        const auto q {one / dst};
        std::cout << "1 / dst returned " << static_cast<float>(q) << "\n";
    }
    catch (const std::exception& e)
    {
        std::cout << "1 / dst threw: " << e.what() << "\n";
    }
    return 0;
}
