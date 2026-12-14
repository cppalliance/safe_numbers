// L06-F3-04 control: the documented narrowing to builtin float in constant evaluation.
// Expected: this TU fails to compile (std::overflow_error in a constant expression).

#include <boost/safe_numbers/bounded_floats.hpp>
using namespace boost::safe_numbers;
constexpr bounded_float<0.0, 1e300> src {1e200};
constexpr auto f {static_cast<float>(src)};
int main()
{
    return 0;
}
