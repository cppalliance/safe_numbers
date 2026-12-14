// L06-F3-04 constant-evaluation probe. If this TU compiles, the conversion of a finite 1e200 to a
// float-basis bounded_float with an infinite bound yields +inf in constant evaluation too.

#include <boost/safe_numbers/bounded_floats.hpp>
#include <limits>

using namespace boost::safe_numbers;

constexpr float finf {std::numeric_limits<float>::infinity()};

constexpr bounded_float<0.0, 1e300> src {1e200};
constexpr auto dst {static_cast<bounded_float<0.0f, finf>>(src)};

static_assert(static_cast<float>(dst) == finf);

int main()
{
    return 0;
}
