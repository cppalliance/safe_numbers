#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
int main(int argc, char**)
{
    const i128 a {static_cast<i128::basis_type>(argc + 5)};
    const i128 b {static_cast<i128::basis_type>(argc)};
    const auto r {sub<overflow_policy::widen>(a, b)};
    return static_cast<int>(sizeof(r));
}
