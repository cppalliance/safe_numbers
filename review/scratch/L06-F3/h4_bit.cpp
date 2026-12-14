// H4: bit_ceil / bit_floor on bounded_uint (noexcept, result built with the checking constructor).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/bit.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

template <class B, class U>
void probe(const char* what, const U x, const bool ceil)
{
    const auto r {sn::run_in_child([&]
    {
        const B b {sn::opaque(x)};
        const auto res {ceil ? bit_ceil(b) : bit_floor(b)};
        std::printf("RESULT %llu\n", static_cast<unsigned long long>(static_cast<U>(res)));
    })};
    std::string out {r.out};
    while (!out.empty() && out.back() == '\n') { out.pop_back(); }
    for (auto& c : out) { if (c == '\n') { c = '|'; } }
    std::printf("%-55s -> %s [%s]\n", what, r.describe().c_str(), out.substr(0, 230).c_str());
}

int main()
{
    probe<bounded_uint<0U, 50U>, std::uint8_t>("bit_ceil(bounded_uint<0,50>{40}) (64 > Max)", std::uint8_t {40}, true);
    probe<bounded_uint<10U, 20U>, std::uint8_t>("bit_floor(bounded_uint<10,20>{12}) (8 < Min)", std::uint8_t {12}, false);
    probe<bounded_uint<0U, 255U>, std::uint8_t>("bit_ceil(bounded_uint<0,255>{200}) (256 > u8)", std::uint8_t {200}, true);
    probe<bounded_uint<0U, 255U>, std::uint8_t>("bit_ceil(bounded_uint<0,255>{129})", std::uint8_t {129}, true);
    probe<bounded_uint<1U, 255U>, std::uint8_t>("bit_ceil(bounded_uint<1,255>{200})", std::uint8_t {200}, true);
    probe<bounded_uint<0U, 65535U>, std::uint16_t>("bit_ceil(bounded_uint<0,65535>{40000})", std::uint16_t {40000}, true);
    probe<bounded_uint<0U, 4294967295U>, std::uint32_t>("bit_ceil(bounded_uint<0,2^32-1>{0x80000001})", 0x80000001U, true);
    probe<bounded_uint<0ULL, 18446744073709551615ULL>, std::uint64_t>("bit_ceil(bounded_uint<0,2^64-1>{2^63+1})", 0x8000000000000001ULL, true);
    probe<bounded_uint<0U, 100000U>, std::uint32_t>("bit_ceil(bounded_uint<0,100000>{70000}) (131072 > Max)", 70000U, true);
    probe<bounded_uint<0U, 200U>, std::uint8_t>("bit_ceil(bounded_uint<0,200>{150}) (256 wraps to 0?)", std::uint8_t {150}, true);
    probe<bounded_uint<0U, 255U>, std::uint8_t>("bit_ceil(bounded_uint<0,255>{100}) control", std::uint8_t {100}, true);
    probe<bounded_uint<0U, 255U>, std::uint8_t>("bit_floor(bounded_uint<0,255>{100}) control", std::uint8_t {100}, false);
    return 0;
}
