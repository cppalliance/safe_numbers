#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <sstream>
#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    std::ostringstream os; os << u32 {5U}; std::istringstream is {"7"}; u32 v {}; is >> v;
    return 0;
}
