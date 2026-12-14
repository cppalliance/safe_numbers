#include <boost/safe_numbers.hpp>
#include <limits>
using namespace boost::safe_numbers;
using U = boost::int128::uint128;
[[gnu::noinline]] u128 q_small() { return std::numeric_limits<u128>::max() / u128 {U {2U}}; }
[[gnu::noinline]] u128 q_big() { return std::numeric_limits<u128>::max() / u128 {U {UINT64_C(1) << 40, 0U}}; }
[[gnu::noinline]] U raw_small() { return std::numeric_limits<U>::max() / U {2U}; }
[[gnu::noinline]] U raw_big() { return std::numeric_limits<U>::max() / U {UINT64_C(1) << 40, 0U}; }
[[gnu::noinline]] u64 q64() { return std::numeric_limits<u64>::max() / u64 {3U}; }
int main() { return static_cast<int>(static_cast<U>(q_small()).low + static_cast<U>(q_big()).low + raw_small().low + raw_big().low + static_cast<std::uint64_t>(q64())) & 1; }
