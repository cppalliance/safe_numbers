// L04-F2-02 diagnostic probe for Clang: must fail to compile. Shows what a user reads.
#include <boost/safe_numbers.hpp>
#include <limits>

using namespace boost::safe_numbers;

constexpr auto ok {FN(f64{-2.0})};
constexpr auto r {FN(f64{-std::numeric_limits<double>::infinity()})};

int main()
{
    return 0;
}
