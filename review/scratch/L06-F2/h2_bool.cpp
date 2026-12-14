// H2: bool and character targets of bounded integer types (C.CONV.TARGETS.1)
#include <boost/safe_numbers/bounded_integers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

template <typename F>
void run(const char* name, F f)
{
    try
    {
        const auto r {f()};
        std::printf("%-44s -> %lld\n", name, static_cast<long long>(r));
    }
    catch (const std::exception& e)
    {
        std::printf("%-44s -> threw %s\n", name, e.what());
    }
}

int main()
{
    const bounded_uint<0U, 100U> a8 {sn::opaque(static_cast<std::uint8_t>(5))};
    const bounded_uint<0U, 1000U> a16 {sn::opaque(static_cast<std::uint16_t>(5))};
    const bounded_uint<0U, 100000U> a32 {sn::opaque(std::uint32_t{5})};
    const bounded_uint<0U, 1000U> one16 {sn::opaque(static_cast<std::uint16_t>(1))};
    const bounded_uint<0U, 1000U> zero16 {sn::opaque(static_cast<std::uint16_t>(0))};

    run("static_cast<bool>(bounded_uint<0,100>{5})", [&] { return static_cast<bool>(a8); });
    run("static_cast<bool>(bounded_uint<0,1000>{5})", [&] { return static_cast<bool>(a16); });
    run("static_cast<bool>(bounded_uint<0,100000>{5})", [&] { return static_cast<bool>(a32); });
    run("static_cast<bool>(bounded_uint<0,1000>{1})", [&] { return static_cast<bool>(one16); });
    run("static_cast<bool>(bounded_uint<0,1000>{0})", [&] { return static_cast<bool>(zero16); });
    run("if (bounded_uint<0,100>{5})", [&] { if (a8) { return 1; } return 0; });
    run("if (bounded_uint<0,1000>{5})", [&] { if (a16) { return 1; } return 0; });
    run("!bounded_uint<0,1000>{5}", [&] { return !a16; });
    run("bounded_uint<0,1000>{5} ? 1 : 0", [&] { return a16 ? 1 : 0; });
    run("static_cast<char8_t>(bounded_uint<0,1000>{5})", [&] { return static_cast<char8_t>(a16); });
    run("static_cast<char16_t>(bounded_uint<0,100000>{5})", [&] { return static_cast<char16_t>(a32); });
    run("static_cast<char32_t>(bounded_uint<0,100>{5})", [&] { return static_cast<char32_t>(a8); });

    const bounded_int<-100, 100> s8 {sn::opaque(static_cast<std::int8_t>(5))};
    const bounded_int<-1000, 1000> s16 {sn::opaque(static_cast<std::int16_t>(300))};
    run("static_cast<char>(bounded_int<-1000,1000>{300})", [&] { return static_cast<char>(s16); });
    run("static_cast<wchar_t>(bounded_int<-100,100>{5})", [&] { return static_cast<wchar_t>(s8); });
    return 0;
}
