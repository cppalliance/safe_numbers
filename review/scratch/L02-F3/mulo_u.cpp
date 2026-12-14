// u128 only: does unsigned 128-bit multiplication link?
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;
int main(int argc, char**)
{
    const u128 c {boost::int128::uint128{static_cast<std::uint64_t>(argc) << 63, 0}};
    try { const auto r {c * c}; static_cast<void>(r); std::printf("u128 mul: no throw (wrong)\n"); return 1; }
    catch (const std::overflow_error& e) { std::printf("u128 mul: %s\n", e.what()); }
    return 0;
}
