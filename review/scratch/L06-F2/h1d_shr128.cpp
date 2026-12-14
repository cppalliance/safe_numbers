#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;
int main()
{
    const bounded_uint<128U, 200U> c {sn::opaque(static_cast<std::uint8_t>(130))};
    const u128 x {sn::opaque(std::uint64_t{1})};
    try { static_cast<void>(x >> static_cast<u128>(c)); std::puts("no throw"); }
    catch (const std::overflow_error& e) { std::printf("threw %s\n", e.what()); }
    return 0;
}
