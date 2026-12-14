#include <boost/safe_numbers.hpp>
#include "oracle/int_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
using namespace boost::safe_numbers;
namespace so = sn::oracle;

int main()
{
    constexpr auto t {so::int_type_of<u64>()};
    const so::big a {so::big {1} << 32};
    const so::big b {(so::big {1} << 32) - 1};
    const auto x {so::expect(t, so::policy::throw_exception, so::op::mul, a, b)};
    const auto ua {sn::opaque(so::from_z<u64>(a))};
    const auto ub {sn::opaque(so::from_z<u64>(b))};
    const auto ob {so::observe([&] { return ua * ub; })};
    if (const auto err {so::check(x, ob)}; !err.empty())
    {
        std::printf("VIOLATION: u64 %s * %s: %s\n", a.str().c_str(), b.str().c_str(), err.c_str());
        return 1;
    }
    return 0;
}
