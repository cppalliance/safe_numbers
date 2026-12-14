// Platform dependence check for L03-F4-02: which safe family converts to plain char.
// -DSRC_UNSIGNED: static_cast<char>(u8); otherwise static_cast<char>(i8).
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <type_traits>

using namespace boost::safe_numbers;

int main()
{
#ifdef SRC_UNSIGNED
    const u8 x {std::uint8_t {65}};
#else
    const i8 x {std::int8_t {65}};
#endif
    const char c {static_cast<char>(x)};
    std::printf("compiles; char is %s; value=%d\n", std::is_signed_v<char> ? "signed" : "unsigned", static_cast<int>(c));
    return 1;
}
