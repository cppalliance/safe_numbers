#include <boost/safe_numbers/byte_conversions.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
int main()
{
    using namespace boost::safe_numbers;
    const i32 x {0x01020304};
    const auto b {to_be_bytes(x)};
    const auto y {from_be_bytes<i32>(std::span<const std::byte, 4> {b})};
    const std::span<const std::byte> d {b};
    const auto z {from_le_bytes<i32>(d)};
    return (x == y && z == byteswap(x)) ? 0 : 1;
}
