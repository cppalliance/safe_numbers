#include <boost/safe_numbers.hpp>
#include <iostream>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
int main()
{
    try { auto r = 0xFF_u128; std::cout << "0xFF_u128 = " << r << "\n"; } catch (const std::exception& e) { std::cout << "0xFF_u128 threw: " << e.what() << "\n"; }
    try { auto r = 1'000_u128; std::cout << "1'000_u128 = " << r << "\n"; } catch (const std::exception& e) { std::cout << "1'000_u128 threw: " << e.what() << "\n"; }
    try { auto r = 017_u128; std::cout << "017_u128 = " << r << "\n"; } catch (const std::exception& e) { std::cout << "017_u128 threw: " << e.what() << "\n"; }
    try { auto r = 3.4028235e38_f32; std::cout << "3.4028235e38_f32 = " << r << "\n"; } catch (const std::exception& e) { std::cout << "3.4028235e38_f32 threw: " << e.what() << "\n"; }
    std::cout << "017_u8 = " << 017_u8 << " 0x10_u8 = " << 0x10_u8 << "\n";
    return 0;
}
