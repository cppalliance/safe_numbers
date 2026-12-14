#include <boost/safe_numbers/signed_integers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main(int argc, char**)
{
    const i128 a {boost::int128::int128{static_cast<std::int64_t>(argc) << 62, 0}};
    const i128 b {boost::int128::int128{0, static_cast<std::uint64_t>(argc + 2)}};
    const auto c {checked_mul(a, b)};
    const auto o {overflowing_mul(a, b)};
    std::printf("checked engaged=%d overflowing flag=%d\n", static_cast<int>(c.has_value()), static_cast<int>(o.second));
    return 0;
}
