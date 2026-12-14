#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <sstream>
#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    std::ostringstream os; os << f64 {5.0}; std::istringstream is {"7"}; f64 v {}; is >> v;
    return 0;
}
