// L03-F1-05: bounded_uint and bounded_int can be constructed from bool.
//
// C.API.BOOL.1: constructing a safe integer from an argument of type bool is a compile error.
// C.UINT.CTOR.2 (which covers the bounded underlying constructors): "Unchanged: construction
// from bool is rejected".
//
// Built with -DSN_CONTROL this file holds the documented rejection (u8 from bool); run.sh
// requires that build to fail with the library's message. Built without it, the file holds the
// bounded constructions; if it compiles, the program prints what the objects hold and returns 1.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

#ifdef SN_CONTROL

int main()
{
    const u8 x(true);
    return static_cast<int>(static_cast<std::uint8_t>(x));
}

#else

int main()
{
    using bu = bounded_uint<0U, 100U>;
    using bi = bounded_int<-100, 100>;

    const bu a(true);
    const bu b {true};
    const bi c(true);
    const bi d {false};

    std::printf("VIOLATION: bounded_uint<0U, 100U>(true) compiles and holds %u\n",
                static_cast<unsigned>(static_cast<std::uint8_t>(a)));
    std::printf("VIOLATION: bounded_uint<0U, 100U>{true} compiles and holds %u\n",
                static_cast<unsigned>(static_cast<std::uint8_t>(b)));
    std::printf("VIOLATION: bounded_int<-100, 100>(true) compiles and holds %d\n",
                static_cast<int>(static_cast<std::int8_t>(c)));
    std::printf("VIOLATION: bounded_int<-100, 100>{false} compiles and holds %d\n",
                static_cast<int>(static_cast<std::int8_t>(d)));
    return 1;
}

#endif
