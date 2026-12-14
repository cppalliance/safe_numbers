#include <boost/safe_numbers/functional.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <unordered_set>
#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    std::unordered_set<f32> s; s.insert(f32 {1.0F});
    return 0;
}
