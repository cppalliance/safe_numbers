// L07-F2 H10: bounded_float exception table (bounded_float.adoc) with constant operands the optimizer can see,
// and with runtime operands, must give the same exception type.
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/limits.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

static int g_bad {};

template <class L>
std::string outcome(L&& f)
{
    try { f(); return "value"; }
    catch (const std::overflow_error& e) { return std::string {"overflow_error: "} + e.what(); }
    catch (const std::underflow_error& e) { return std::string {"underflow_error: "} + e.what(); }
    catch (const std::domain_error& e) { return std::string {"domain_error: "} + e.what(); }
    catch (const std::exception& e) { return std::string {"other: "} + e.what(); }
}

template <class L1, class L2>
void expect(const char* what, const char* want, L1&& constant_form, L2&& runtime_form)
{
    const auto a {outcome(constant_form)};
    const auto b {outcome(runtime_form)};
    if (a != want || b != want)
    {
        ++g_bad;
        std::printf("VIOLATION: %s: expected \"%s\"; constant operands \"%s\"; runtime operands \"%s\"\n", what, want, a.c_str(), b.c_str());
    }
}

constexpr float fmx {std::numeric_limits<float>::max()};
constexpr float finf {std::numeric_limits<float>::infinity()};
constexpr double dmx {std::numeric_limits<double>::max()};
constexpr double dinf {std::numeric_limits<double>::infinity()};

using unit = bounded_float<0.0f, 1.0f>;
using full = bounded_float<-fmx, fmx>;
using wide = bounded_float<-finf, finf>;
using dfull = bounded_float<-dmx, dmx>;
using dwide = bounded_float<-dinf, dinf>;
using sym = bounded_float<-1.0, 1.0>;

#define O(x) sn::opaque(x)

int main()
{
    const char* oor {"domain_error: bounded_float value out of range"};
    const char* nanv {"domain_error: bounded_float NaN value"};
    expect("construct 1.5 into [0,1]", oor, [] { (void)unit {1.5f}; }, [] { (void)unit {O(1.5f)}; });
    expect("construct -0.0 into [0,1]", "value", [] { (void)unit {-0.0f}; }, [] { (void)unit {O(-0.0f)}; });
    expect("construct below", oor, [] { (void)unit {-1e-45f}; }, [] { (void)unit {O(-1e-45f)}; });
    expect("construct qNaN", nanv, [] { (void)unit {std::numeric_limits<float>::quiet_NaN()}; },
           [] { (void)unit {O(std::numeric_limits<float>::quiet_NaN())}; });
    expect("construct sNaN", nanv, [] { (void)unit {std::numeric_limits<float>::signaling_NaN()}; },
           [] { (void)unit {O(std::numeric_limits<float>::signaling_NaN())}; });
    expect("construct inf into [0,1]", oor, [] { (void)unit {finf}; }, [] { (void)unit {O(finf)}; });
    expect("construct inf into [-inf,inf]", "value", [] { (void)wide {finf}; }, [] { (void)wide {O(finf)}; });
    expect("0.75 + 0.75 in [0,1]", oor, [] { (void)(unit {0.75f} + unit {0.75f}); }, [] { (void)(unit {O(0.75f)} + unit {O(0.75f)}); });
    expect("0.25 - 0.75 in [0,1]", oor, [] { (void)(unit {0.25f} - unit {0.75f}); }, [] { (void)(unit {O(0.25f)} - unit {O(0.75f)}); });
    expect("0.5 * 0.5 in [0,1]", "value", [] { (void)(unit {0.5f} * unit {0.5f}); }, [] { (void)(unit {O(0.5f)} * unit {O(0.5f)}); });
    expect("1 / 0.5 in [0,1]", oor, [] { (void)(unit {1.0f} / unit {0.5f}); }, [] { (void)(unit {O(1.0f)} / unit {O(0.5f)}); });
    expect("1 / 0 in [0,1]", "domain_error: Division by zero detected in f32 division", [] { (void)(unit {1.0f} / unit {0.0f}); },
           [] { (void)(unit {O(1.0f)} / unit {O(0.0f)}); });
    expect("0 / 0 in [0,1]", "domain_error: Invalid operation (IEEE 754-2008 section 7.2) detected in f32 division",
           [] { (void)(unit {0.0f} / unit {0.0f}); }, [] { (void)(unit {O(0.0f)} / unit {O(0.0f)}); });
    expect("max + max", "overflow_error: Overflow detected in f32 addition", [] { (void)(full {fmx} + full {fmx}); },
           [] { (void)(full {O(fmx)} + full {O(fmx)}); });
    expect("-max - max", "underflow_error: Underflow detected in f32 subtraction", [] { (void)(full {-fmx} - full {fmx}); },
           [] { (void)(full {O(-fmx)} - full {O(fmx)}); });
    expect("max * max", "overflow_error: Overflow detected in f32 multiplication", [] { (void)(full {fmx} * full {fmx}); },
           [] { (void)(full {O(fmx)} * full {O(fmx)}); });
    expect("max * -max", "underflow_error: Underflow detected in f32 multiplication", [] { (void)(full {fmx} * full {-fmx}); },
           [] { (void)(full {O(fmx)} * full {O(-fmx)}); });
    expect("max / denorm", "overflow_error: Overflow detected in f32 division", [] { (void)(full {fmx} / full {1e-45f}); },
           [] { (void)(full {O(fmx)} / full {O(1e-45f)}); });
    expect("max + ulp/4 stays max", "value", [] { (void)(full {fmx} + full {0x1p101f}); }, [] { (void)(full {O(fmx)} + full {O(0x1p101f)}); });
    expect("inf / inf", "domain_error: Invalid operation (IEEE 754-2008 section 7.2) detected in f32 division",
           [] { (void)(wide {finf} / wide {finf}); }, [] { (void)(wide {O(finf)} / wide {O(finf)}); });
    expect("inf - inf", "domain_error: Invalid operation (IEEE 754-2008 section 7.2) detected in f32 subtraction",
           [] { (void)(wide {finf} - wide {finf}); }, [] { (void)(wide {O(finf)} - wide {O(finf)}); });
    expect("inf + 1", "overflow_error: Overflow detected in f32 addition", [] { (void)(wide {finf} + wide {1.0f}); },
           [] { (void)(wide {O(finf)} + wide {O(1.0f)}); });
    expect("1 / inf", "value", [] { (void)(wide {1.0f} / wide {finf}); }, [] { (void)(wide {O(1.0f)} / wide {O(finf)}); });
    expect("0 * inf", "domain_error: Invalid operation (IEEE 754-2008 section 7.2) detected in f32 multiplication",
           [] { (void)(wide {0.0f} * wide {finf}); }, [] { (void)(wide {O(0.0f)} * wide {O(finf)}); });
    const char* nar {"overflow_error: bounded_float narrowing conversion overflow"};
    expect("narrow 1e300", nar, [] { (void)static_cast<float>(dfull {1e300}); }, [] { (void)static_cast<float>(dfull {O(1e300)}); });
    expect("narrow -1e300", nar, [] { (void)static_cast<float>(dfull {-1e300}); }, [] { (void)static_cast<float>(dfull {O(-1e300)}); });
    expect("narrow just above float max (rounds to max)", "value", [] { (void)static_cast<float>(dfull {0x1.fffffe0000001p+127}); },
           [] { (void)static_cast<float>(dfull {O(0x1.fffffe0000001p+127)}); });
    expect("narrow midpoint above float max (rounds to inf)", nar, [] { (void)static_cast<float>(dfull {0x1.ffffffp+127}); },
           [] { (void)static_cast<float>(dfull {O(0x1.ffffffp+127)}); });
    expect("narrow below midpoint", "value", [] { (void)static_cast<float>(dfull {0x1.fffffefffffffp+127}); },
           [] { (void)static_cast<float>(dfull {O(0x1.fffffefffffffp+127)}); });
    expect("narrow inf", "value", [] { (void)static_cast<float>(dwide {dinf}); }, [] { (void)static_cast<float>(dwide {O(dinf)}); });
    expect("narrow tiny to zero", "value", [] { (void)static_cast<float>(sym {1e-300}); }, [] { (void)static_cast<float>(sym {O(1e-300)}); });
    expect("widen", "value", [] { (void)static_cast<double>(unit {0.5f}); }, [] { (void)static_cast<double>(unit {O(0.5f)}); });
    {
        unit x {0.75f};
        expect("+= out of range", oor, [&] { x += unit {0.75f}; }, [&] { x += unit {O(0.75f)}; });
        if (static_cast<float>(x) != 0.75f) { ++g_bad; std::printf("VIOLATION: += changed the left operand\n"); }
        expect("*= in range", "value", [&] { x *= unit {0.5f}; }, [&] { x *= unit {O(1.0f)}; });
        if (static_cast<float>(x) != 0.375f) { ++g_bad; std::printf("VIOLATION: *= value\n"); }
    }
    std::printf("bfvis: bad=%d\n", g_bad);
    return g_bad != 0;
}
