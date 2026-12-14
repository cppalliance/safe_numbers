#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <memory>
#include <optional>
#include <vector>
#include "oracle/opaque.hpp"
using namespace boost::safe_numbers;
int main()
{
    const auto p {std::make_unique<u8>(300)};
    std::vector<u8> v; v.emplace_back(300);
    const std::optional<u8> o {std::in_place, 300};
    std::printf("make_unique<u8>(300)=%u emplace_back(300)=%u optional in_place 300=%u\n", static_cast<unsigned>(static_cast<std::uint8_t>(*p)),
                static_cast<unsigned>(static_cast<std::uint8_t>(v[0])), static_cast<unsigned>(static_cast<std::uint8_t>(*o)));
#ifdef NARROW
    int n {sn::opaque(300)};
    const u8 x {n};
    std::printf("int n = 300; u8 x {n} -> %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(x)));
#endif
    return 0;
}
