#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
using namespace boost::safe_numbers;
constexpr auto f() -> int
{
    char buf[16] {};
    const auto r {boost::charconv::to_chars(buf, buf + 16, u8 {255}, 2)};
    return static_cast<int>(r.ptr - buf);
}
static_assert(f() == 8);
int main() { return 0; }
