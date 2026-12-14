// L02-F2-03 mechanism check (validator). No safe_numbers header: Boost.Int128 only.
// A std::filebuf subclass counts pbackfail calls that return eof while uint128 values are
// extracted from a pipe, and reports the first extraction after which the stream is bad.

#include <boost/int128/int128.hpp>
#include <boost/int128/iostream.hpp>
#include <cstdio>
#include <fstream>
#include <istream>
#include <string>
#include <unistd.h>

struct spy_filebuf : std::filebuf
{
    int pback_calls {0};
    int pback_failed {0};

    int_type pbackfail(int_type c) override
    {
        ++pback_calls;
        const auto r {std::filebuf::pbackfail(c)};
        if (traits_type::eq_int_type(r, traits_type::eof()))
        {
            ++pback_failed;
        }
        return r;
    }
};

int main()
{
    std::string text {};
    for (int i {0}; i < 1000; ++i)
    {
        text += std::to_string(1000000 + i);
        text += i < 999 ? "," : "\n";
    }

    int fds[2] {};
    if (pipe(fds) != 0 || write(fds[1], text.data(), text.size()) != static_cast<ssize_t>(text.size()))
    {
        return 2;
    }
    close(fds[1]);

    spy_filebuf buf {};
    if (buf.open("/dev/fd/" + std::to_string(fds[0]), std::ios_base::in) == nullptr)
    {
        return 2;
    }
    std::istream in {&buf};

    boost::int128::uint128 value {};
    char comma {};
    int values {0};
    while (true)
    {
        const int failed_before {buf.pback_failed};
        in >> value;
        if (!in)
        {
            std::printf("extraction %d: stored low word %llu, bad=%d fail=%d eof=%d, pbackfail calls returning eof during it: %d\n",
                        values, static_cast<unsigned long long>(value.low), in.bad() ? 1 : 0, in.fail() ? 1 : 0, in.eof() ? 1 : 0,
                        buf.pback_failed - failed_before);
            break;
        }
        ++values;
        in >> comma;
    }
    std::printf("good extractions: %d of 1000; pbackfail calls: %d, of which returned eof: %d\n",
                values, buf.pback_calls, buf.pback_failed);

    // What the stream holds next once the error state is cleared
    in.clear();
    std::string rest {};
    in >> rest;
    std::printf("after clear(), next 24 chars: \"%s\"\n", rest.substr(0, 24).c_str());
    return values == 1000 ? 0 : 1;
}
