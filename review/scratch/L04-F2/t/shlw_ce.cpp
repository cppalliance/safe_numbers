#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
constexpr auto r {shl<overflow_policy::widen>(u8 {1}, u8 {7})};
int main() { return static_cast<int>(static_cast<std::uint8_t>(r)); }
