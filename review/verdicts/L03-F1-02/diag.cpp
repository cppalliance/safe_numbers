// L03-F1-02 validator: which diagnostics a compiler gives for a token of 2^64 or more.
#include <boost/safe_numbers/literals.hpp>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
constexpr u8 a {18446744073709551871_u8};
constexpr i64 b {18446744073709551617_i64};
#ifdef DIAG_BUILTIN
constexpr auto c {18446744073709551616ULL};
#endif
int main()
{
    return static_cast<std::uint8_t>(a) == 255 ? 0 : 1;
}
