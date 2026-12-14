// L01-F3-03 minimized: f64 to_chars, scientific, precision near INT_MAX.
// A: 64 byte buffer. The result is right, but floff.hpp:1530 has computed INT_MAX + 1 in int.
//    Only a UBSan-instrumented Boost.Charconv (config clang-fuzz) shows it.
// B: precision INT_MAX - 6 is the last one whose size sum fits an int: 2147483647 characters.
// C: precision INT_MAX - 5 needs 2147483648 characters, which the 2^31 + 4096 byte buffer holds.
// D: precision INT_MAX needs 2147483653 characters, which the buffer holds too.
// Exit 0: contract holds; 1: violated; 2: setup problem.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <system_error>

int main()
{
    using boost::charconv::chars_format;
    const boost::safe_numbers::f64 v {1.5};
    int bad {0};

    char small[64] {};
    const auto a {boost::charconv::to_chars(small, small + 64, v, chars_format::scientific, 2147483647)};
    std::printf("A ec=%d at_last=%d\n", static_cast<int>(a.ec), static_cast<int>(a.ptr == small + 64));
    if (a.ec != std::errc::value_too_large || a.ptr != small + 64)
    {
        std::printf("VIOLATION: A: a 64 byte buffer cannot hold the text\n");
        ++bad;
    }

    const std::size_t cap {2147487744U};
    char* const buf {static_cast<char*>(std::malloc(cap))};
    if (buf == nullptr)
    {
        std::printf("setup problem: no memory\n");
        return 2;
    }

    const auto b {boost::charconv::to_chars(buf, buf + cap, v, chars_format::scientific, 2147483641)};
    std::printf("B ec=%d len=%lld\n", static_cast<int>(b.ec), static_cast<long long>(b.ptr - buf));
    if (b.ec != std::errc {} || b.ptr - buf != 2147483647LL || std::memcmp(buf, "1.50", 4) != 0 || std::memcmp(b.ptr - 5, "0e+00", 5) != 0)
    {
        std::printf("setup problem: control B is not 2147483647 characters\n");
        std::free(buf);
        return 2;
    }

    const auto c {boost::charconv::to_chars(buf, buf + cap, v, chars_format::scientific, 2147483642)};
    std::printf("C ec=%d len=%lld\n", static_cast<int>(c.ec), static_cast<long long>(c.ptr - buf));
    if (c.ec != std::errc {} || c.ptr - buf != 2147483648LL)
    {
        std::printf("VIOLATION: C: precision INT_MAX - 5 must give 2147483648 characters\n");
        ++bad;
    }

    const auto d {boost::charconv::to_chars(buf, buf + cap, v, chars_format::scientific, 2147483647)};
    std::printf("D ec=%d len=%lld\n", static_cast<int>(d.ec), static_cast<long long>(d.ptr - buf));
    if (d.ec != std::errc {} || d.ptr - buf != 2147483653LL)
    {
        std::printf("VIOLATION: D: precision INT_MAX must give 2147483653 characters\n");
        ++bad;
    }

    std::free(buf);
    return bad != 0 ? 1 : 0;
}
