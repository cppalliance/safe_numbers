#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cmath>
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;
using BF = bounded_float<0.0f, 1.0f>;
using BD = bounded_float<0.0, 1.0>;
using BU = bounded_uint<0U, 100U>;
using BI = bounded_int<-100, 100>;

template <class F>
void show(const char* what, F f)
{
    try
    {
        const auto v {f()};
        std::printf("%-44s holds %a (signbit %d)\n", what, static_cast<double>(v), static_cast<int>(std::signbit(static_cast<double>(v))));
    }
    catch (const std::exception& e)
    {
        std::printf("%-44s throws %s\n", what, e.what());
    }
}

int main()
{
    show("BF(1.0000000001)", [] { return static_cast<float>(BF(sn::opaque(1.0000000001))); });
    show("BF{1.0000000001}", [] { return static_cast<float>(BF {1.0000000001}); });
    show("BF(-1e-50)", [] { return static_cast<float>(BF(sn::opaque(-1e-50))); });
    show("BF(1.00000001L)", [] { return static_cast<float>(BF(sn::opaque(1.00000001L))); });
    show("BF(1)", [] { return static_cast<float>(BF(sn::opaque(1))); });
    show("BF(true)", [] { return static_cast<float>(BF(true)); });
    show("BF(16777217) [int > 2^24]", [] { return static_cast<float>(bounded_float<0.0f, 16777216.0f>(sn::opaque(16777217))); });
    show("BD(1.0000000001)", [] { return static_cast<double>(BD(sn::opaque(1.0000000001))); });
    show("BD(0.5f)", [] { return static_cast<double>(BD(sn::opaque(0.5f))); });
    show("BD(9007199254740993LL) [2^53+1]", [] { return static_cast<double>(bounded_float<0.0, 9007199254740992.0>(sn::opaque(9007199254740993LL))); });
    show("BU(true)", [] { return static_cast<double>(static_cast<std::uint8_t>(BU(true))); });
    show("BU{true}", [] { return static_cast<double>(static_cast<std::uint8_t>(BU {true})); });
    show("BI(true)", [] { return static_cast<double>(static_cast<std::int8_t>(BI(true))); });
    show("BI{false}", [] { return static_cast<double>(static_cast<std::int8_t>(BI {false})); });
    return 0;
}
