#include <boost/safe_numbers/unsigned_integers.hpp>
#include <iostream>
#include <stdexcept>
using namespace boost::safe_numbers;
template <typename F> void show(const char* what, F f)
{
    try { std::cout << what << " -> " << static_cast<unsigned>(static_cast<std::uint8_t>(f())) << "\n"; }
    catch (const std::overflow_error& e) { std::cout << what << " -> overflow_error: " << e.what() << "\n"; }
    catch (const std::domain_error& e) { std::cout << what << " -> domain_error: " << e.what() << "\n"; }
    catch (const std::exception& e) { std::cout << what << " -> other: " << e.what() << "\n"; }
}
int main()
{
    volatile std::uint8_t one {1}, seven {7}, six {6}, zero {0}, x80 {0x80}, eight{8}, nine{9};
    show("u8{1}<<u8{7}", [&]{ return u8{one} << u8{seven}; });
    show("u8{1}<<u8{6}", [&]{ return u8{one} << u8{six}; });
    show("u8{0x80}<<u8{0}", [&]{ return u8{x80} << u8{zero}; });
    show("u8{0}<<u8{7}", [&]{ return u8{zero} << u8{seven}; });
    show("u8{0}<<u8{8}", [&]{ return u8{zero} << u8{eight}; });
    show("u8{0x80}>>u8{7}", [&]{ return u8{x80} >> u8{seven}; });
    auto r = overflowing_shl(u8{one}, u8{nine});
    std::cout << "overflowing_shl(1,9) = " << (unsigned)static_cast<std::uint8_t>(r.first) << "," << r.second << "\n";
    auto r2 = overflowing_shl(u8{one}, u8{seven});
    std::cout << "overflowing_shl(1,7) = " << (unsigned)static_cast<std::uint8_t>(r2.first) << "," << r2.second << "\n";
    auto r3 = saturating_shl(u8{one}, u8{seven});
    std::cout << "saturating_shl(1,7) = " << (unsigned)static_cast<std::uint8_t>(r3) << "\n";
    std::cout << "checked_shl(1,7).has_value = " << checked_shl(u8{one}, u8{seven}).has_value() << "\n";
    return 0;
}
