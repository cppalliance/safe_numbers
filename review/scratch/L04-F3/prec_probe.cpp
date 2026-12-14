// Float to_chars with extreme precision arguments (special builtin argument values), exact-size heap buffers.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <climits>
#include <cstdio>
#include <limits>
#include <vector>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

int main()
{
    const double vals[] {1.5, 1e300, 1e-300, 0.0, -0.0, std::numeric_limits<double>::max(), std::numeric_limits<double>::denorm_min(), 123456.789, -2.5e-7};
    const int precs[] {-1, -2, 0, 1, 6, 17, 100, 400, 767, 1000, 5000, INT_MAX, INT_MAX - 1, INT_MIN, INT_MIN + 1, -1000};
    const chars_format fmts[] {chars_format::general, chars_format::scientific, chars_format::fixed, chars_format::hex};
    const std::size_t sizes[] {0, 1, 2, 8, 24, 64, 512, 2048, 8192};
    unsigned long long acc {0};
    long cases {0};
    long past {0};
    for (const auto v : vals)
    {
        for (const auto p : precs)
        {
            for (const auto f : fmts)
            {
                for (const auto n : sizes)
                {
                    std::vector<char> buf(n);
                    const f64 x {sn::opaque(v)};
                    const auto r {boost::charconv::to_chars(buf.data(), buf.data() + n, x, f, sn::opaque(p))};
                    ++cases;
                    if (r.ptr > buf.data() + n || r.ptr < buf.data())
                    {
                        ++past;
                        std::printf("VIOLATION: to_chars(f64 %g, fmt %d, precision %d) into %zu bytes returned ptr outside the buffer (offset %lld), ec %d\n",
                                    v, static_cast<int>(f), p, n, static_cast<long long>(r.ptr - buf.data()), static_cast<int>(r.ec));
                    }
                    acc = acc * 1099511628211ULL + static_cast<unsigned long long>(r.ptr - buf.data()) + static_cast<unsigned long long>(static_cast<int>(r.ec));
                    const f32 y {sn::opaque(static_cast<float>(v))};
                    const auto r2 {boost::charconv::to_chars(buf.data(), buf.data() + n, y, f, sn::opaque(p))};
                    acc = acc * 1099511628211ULL + static_cast<unsigned long long>(r2.ptr - buf.data()) + static_cast<unsigned long long>(static_cast<int>(r2.ec));
                    ++cases;
                }
            }
        }
    }
    std::printf("cases %ld past-the-end %ld hash %016llx\n", cases, past, acc);
    return past == 0 ? 0 : 1;
}
