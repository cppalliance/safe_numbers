#include <boost/int128/int128.hpp>
#include <limits>
int main() { return std::numeric_limits<boost::int128::uint128>::has_denorm == std::denorm_absent ? 0 : 1; }
