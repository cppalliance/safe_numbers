#include <boost/safe_numbers.hpp>
#include <iostream>
#include <cstdint>

using namespace boost::safe_numbers;

int main()
{
    const auto r {overflowing_shl(u8{1}, u8{7})};
    std::cout << "overflowing_shl(1,7) = (" << static_cast<unsigned>(static_cast<std::uint8_t>(r.first)) << ", " << r.second << ")\n";
    const auto s {saturating_shl(u8{1}, u8{7})};
    std::cout << "saturating_shl(1,7) = " << static_cast<unsigned>(static_cast<std::uint8_t>(s)) << "\n";
    const auto c {checked_shl(u8{1}, u8{7})};
    std::cout << "checked_shl(1,7) engaged = " << c.has_value() << "\n";
    const auto ok {u8{1} << u8{6}};
    std::cout << "1 << 6 = " << static_cast<unsigned>(static_cast<std::uint8_t>(ok)) << "\n";
    return 0;
}
