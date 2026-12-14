#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
static_assert(std::is_unsigned_v<unsigned _BitInt(7)>);
static_assert(sizeof(unsigned _BitInt(7)) == sizeof(std::uint8_t));
static_assert(static_cast<unsigned _BitInt(7)>(u8 {200}) == 72);
static_assert(static_cast<_BitInt(7)>(i8 {100}) == -28);
int main() { return 0; }
