// H3d: precision near INT_MAX with a buffer that is really big enough (2^31 + 4096 bytes).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

int main(int argc, char** argv)
{
    const std::size_t cap {(std::size_t {1} << 31) + 4096};
    char* buf {static_cast<char*>(std::malloc(cap))};
    if (buf == nullptr)
    {
        std::printf("no memory\n");
        return 2;
    }
    const int which {argc > 1 ? std::atoi(argv[1]) : 0};
    const chars_format fmts[] {chars_format::scientific, chars_format::fixed, chars_format::general, chars_format::hex};
    const char* fn[] {"scientific", "fixed", "general", "hex"};
    const int precs[] {INT_MAX, INT_MAX - 1, INT_MAX - 5, INT_MAX - 100};
    const f64 v {1.5};
    for (const int prec : precs)
    {
        const auto r {boost::charconv::to_chars(buf, buf + cap, v, fmts[which], prec)};
        std::printf("%s prec %d cap %zu: ec %d, ptr-first %td", fn[which], prec, cap, static_cast<int>(r.ec), r.ptr - buf);
        if (r.ec == std::errc {} && r.ptr - buf <= 20 && r.ptr >= buf)
        {
            std::printf(" text [%.*s]", static_cast<int>(r.ptr - buf), buf);
        }
        if (r.ec == std::errc {} && r.ptr - buf > 20 && r.ptr <= buf + cap)
        {
            std::printf(" head [%.12s] tail [%.8s]", buf, r.ptr - 8);
        }
        std::printf("\n");
        std::fflush(stdout);
    }
    std::free(buf);
    return 0;
}
