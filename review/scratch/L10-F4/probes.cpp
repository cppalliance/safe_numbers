// Semantic probes P1 to P5, P7, P10 of comparisons.adoc (runtime operands)
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

template <typename F>
std::string outcome(F f)
{
    try { f(); return "value"; }
    catch (const std::overflow_error&) { return "overflow_error"; }
    catch (const std::underflow_error&) { return "underflow_error"; }
    catch (const std::domain_error&) { return "domain_error"; }
    catch (const std::exception&) { return "other"; }
}

int main()
{
    int bad {};
    const auto chk {[&bad](const char* name, const std::string& got, const char* want)
    {
        if (got != want) { std::printf("MISMATCH %s: got %s want %s\n", name, got.c_str(), want); ++bad; }
    }};
    chk("P1", outcome([] { const u8 a {sn::opaque(std::uint8_t {255})}; const u8 b {sn::opaque(std::uint8_t {1})}; (void)(a + b); }), "overflow_error");
    chk("P2", outcome([] { const u32 a {sn::opaque(0U)}; const u32 b {sn::opaque(1U)}; (void)(a - b); }), "underflow_error");
    chk("P3", outcome([] { const u32 a {sn::opaque(0x80000000U)}; const u32 b {sn::opaque(2U)}; (void)(a * b); }), "overflow_error");
    chk("P4", outcome([] { const i32 a {sn::opaque(std::numeric_limits<std::int32_t>::min())}; const i32 b {sn::opaque(-1)}; (void)(a / b); }), "overflow_error");
    chk("P5", outcome([] { const u32 a {sn::opaque(7U)}; const u32 b {sn::opaque(0U)}; (void)(a / b); }), "domain_error");
    chk("P7", outcome([] { const u32 a {sn::opaque(300U)}; (void)static_cast<std::uint8_t>(a); }), "domain_error");
    chk("P10", outcome([] { using b = bounded_uint<0U, 100U>; const b x {sn::opaque(std::uint8_t {60})}; const b y {sn::opaque(std::uint8_t {50})}; (void)(x + y); }), "domain_error");
    std::printf("probe mismatches: %d\n", bad);
    return bad;
}
