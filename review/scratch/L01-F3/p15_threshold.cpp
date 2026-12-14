// H5: smallest distance from INT_MAX at which UBSan reports (run under clang-fuzz).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace boost::safe_numbers;
using boost::charconv::chars_format;
int main(int argc, char** argv)
{
    const int k {std::atoi(argv[1])};
    const int which {std::atoi(argv[2])};
    char buf[64];
    const double vals[] {1.5, 1e300, std::numeric_limits<double>::max(), 1e-300};
    const f64 v {vals[which / 2]};
    const auto r {boost::charconv::to_chars(buf, buf + 64, v, which % 2 == 0 ? chars_format::scientific : chars_format::fixed, INT_MAX - k)};
    std::printf("k %d which %d ec %d\n", k, which, static_cast<int>(r.ec));
    return 0;
}
