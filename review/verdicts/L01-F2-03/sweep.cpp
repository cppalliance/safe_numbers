// L01-F2-03 validator: how common is the shortest-scientific overflow for ordinary values?
// x = i * 0.1 for i in [1, 100000]; buffer one byte shorter than the text.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstring>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

int main()
{
    auto total {0};
    auto wrote_past {0};
    auto reported {0};

    for (auto i {1}; i <= 100000; ++i)
    {
        const f64 x {static_cast<double>(i) * 0.1};

        char big[64];
        const auto full {boost::charconv::to_chars(big, big + sizeof(big), x, chars_format::scientific)};
        const auto len {static_cast<int>(full.ptr - big)};

        char buf[64];
        std::memset(buf, '#', sizeof(buf));
        const auto r {boost::charconv::to_chars(buf, buf + len - 1, x, chars_format::scientific)};

        ++total;
        if (buf[len - 1] != '#' || r.ptr > buf + len - 1)
        {
            ++wrote_past;
        }
        else if (r.ec == std::errc::value_too_large)
        {
            ++reported;
        }
    }

    std::printf("scientific, buffer = length - 1: %d calls, %d wrote past last, %d reported value_too_large\n",
                total, wrote_past, reported);
    return wrote_past != 0 ? 1 : 0;
}
