// Does a signed 128-bit multiplication link and run on this target with this compiler?
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;
int main(int argc, char**)
{
    const i128 a {boost::int128::int128{static_cast<std::int64_t>(argc) << 62, 0}};
    const i128 b {boost::int128::int128{0, static_cast<std::uint64_t>(argc + 2)}};
    const u128 c {boost::int128::uint128{static_cast<std::uint64_t>(argc) << 63, 0}};
    int rc {0};
    try { const auto r {a * b}; static_cast<void>(r); std::printf("i128 mul: no throw (wrong)\n"); rc = 1; }
    catch (const std::overflow_error& e) { std::printf("i128 mul: %s\n", e.what()); }
    try { const auto r {c * c}; static_cast<void>(r); std::printf("u128 mul: no throw (wrong)\n"); rc = 1; }
    catch (const std::overflow_error& e) { std::printf("u128 mul: %s\n", e.what()); }
    const auto ok {i128{boost::int128::int128{-7}} * i128{boost::int128::int128{6}}};
    std::printf("ok=%d\n", static_cast<int>(static_cast<std::int64_t>(ok)));
    return rc;
}
