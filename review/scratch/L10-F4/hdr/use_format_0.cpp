#include <boost/safe_numbers/format.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <string>
#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)std::format("{}", i64 {5});
    return 0;
}
