#include <boost/safe_numbers/signed_integers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main(int argc, char**)
{
    const i128 a {boost::int128::int128{static_cast<std::int64_t>(argc) << 62, 0}};
    const i128 b {boost::int128::int128{0, static_cast<std::uint64_t>(argc + 2)}};
#if defined(USE_SAT)
    const auto c {saturating_mul(a, b)};
#elif defined(USE_STRICT)
    const auto c {strict_mul(b, b)};
#elif defined(USE_GENERIC)
    const auto c {mul<overflow_policy::saturate>(a, b)};
#elif defined(USE_COMPOUND)
    auto c {b}; c *= b;
#endif
    std::printf("%d\n", static_cast<int>(static_cast<std::int64_t>(static_cast<boost::int128::int128>(c) >> 100)));
    return 0;
}
