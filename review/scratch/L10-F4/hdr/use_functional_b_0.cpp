#include <boost/safe_numbers/functional.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <unordered_set>
#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    std::unordered_set<bounded_float<0.0, 1.0>> s; s.insert(bounded_float<0.0, 1.0> {1.0});
    return 0;
}
