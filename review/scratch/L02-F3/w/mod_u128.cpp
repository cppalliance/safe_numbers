#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
int main(int argc, char**)
{
    const u128 a {static_cast<u128::basis_type>(argc + 5)};
    const u128 b {static_cast<u128::basis_type>(argc)};
    const auto r {mod<overflow_policy::widen>(a, b)};
    return static_cast<int>(sizeof(r));
}
