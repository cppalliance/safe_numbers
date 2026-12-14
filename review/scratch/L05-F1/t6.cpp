// Strict failure while the process is already exiting (static destructor, atexit handler).
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace boost::safe_numbers;

static int mode {0};

struct later
{
    ~later()
    {
        std::puts("later: destructor ran");
        std::fflush(stdout);
    }
};

struct failing
{
    ~failing()
    {
        if (mode == 1)
        {
            strict_u8 a {sn::opaque(std::uint8_t {255})};
            a += strict_u8 {std::uint8_t {1}};
            std::printf("after strict failure in destructor: %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(a)));
            std::fflush(stdout);
        }
    }
};

static later l1 {};
static failing f1 {};

static void handler()
{
    if (mode == 2)
    {
        const strict_i32 a {sn::opaque(INT32_MIN)};
        const auto r {a / strict_i32 {-1}};
        std::printf("after strict failure in atexit handler: %d\n", static_cast<int>(static_cast<std::int32_t>(r)));
        std::fflush(stdout);
    }
}

int main(int argc, char** argv)
{
    mode = argc > 1 ? std::atoi(argv[1]) : 0;
    std::atexit(handler);
    std::puts("main returns 0");
    std::fflush(stdout);
    return 0;
}
