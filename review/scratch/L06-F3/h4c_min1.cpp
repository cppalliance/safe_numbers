#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
using namespace boost::safe_numbers;
using b1 = bounded_uint<1U, 100U>;
int main()
{
    int returned {};
    int total {};
    for (unsigned a {1}; a <= 100; a += 3)
    {
        for (unsigned b {1}; b <= 100; b += 7)
        {
            const auto r {sn::run_in_child([&] { static_cast<void>(div_ceil(b1 {sn::opaque(static_cast<std::uint8_t>(a))}, b1 {sn::opaque(static_cast<std::uint8_t>(b))})); })};
            ++total;
            returned += r.how == sn::child_end::returned ? 1 : 0;
        }
    }
    std::printf("div_ceil on bounded_uint<1,100>: %d of %d calls returned\n", returned, total);
    return 0;
}
