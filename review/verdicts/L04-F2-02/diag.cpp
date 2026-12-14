// L04-F2-02 diagnostic probe: must fail to compile. Shows what a user reads.
#include <boost/safe_numbers.hpp>
#include <limits>

using namespace boost::safe_numbers;

#ifdef USE_ADD
constexpr auto r {f64{-std::numeric_limits<double>::infinity()} + f64{-1.0}};
#else
constexpr auto r {floor(f64{-std::numeric_limits<double>::infinity()})};
#endif

int main()
{
    return 0;
}
