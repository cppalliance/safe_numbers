// Is hypot at the frontier a constant expression on GCC, for the bare function and the wrapper?
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

inline constexpr double mx {std::numeric_limits<double>::max()};
inline constexpr double yc {0x1.6a09e667f3bcdp+997};
inline constexpr double yb {0x1.6a09e667f3bccp+997};   // one below: exact result rounds to max
inline constexpr double yh {0x1.7p+997};                // well above, libm still finite?

int main()
{
    std::printf("bare  std::hypot(max, yb) constant: %d\n", SN_IS_CONSTANT(std::hypot(mx, yb)));
    std::printf("bare  std::hypot(max, yc) constant: %d\n", SN_IS_CONSTANT(std::hypot(mx, yc)));
    std::printf("wrap  hypot(max, yb) constant: %d\n", SN_IS_CONSTANT(hypot(f64 {mx}, f64 {yb})));
    std::printf("wrap  hypot(max, yc) constant: %d\n", SN_IS_CONSTANT(hypot(f64 {mx}, f64 {yc})));
    std::printf("runtime std::hypot(max, yb) = %a\n", std::hypot(sn::opaque(mx), sn::opaque(yb)));
    std::printf("runtime std::hypot(max, yc) = %a\n", std::hypot(sn::opaque(mx), sn::opaque(yc)));
    std::printf("runtime std::hypot(max, yh) = %a\n", std::hypot(sn::opaque(mx), sn::opaque(yh)));
    // -O2 folding with visible constants: does the optimizer fold the runtime call differently?
    const f64 a {mx};
    const f64 b {yc};
    try { const auto r {hypot(a, b)}; std::printf("wrapper with visible constants: %a\n", static_cast<double>(r)); }
    catch (const std::exception& e) { std::printf("wrapper with visible constants threw: %s\n", e.what()); }
    try { const auto r {hypot(f64 {sn::opaque(mx)}, f64 {sn::opaque(yc)})}; std::printf("wrapper with opaque operands: %a\n", static_cast<double>(r)); }
    catch (const std::exception& e) { std::printf("wrapper with opaque operands threw: %s\n", e.what()); }
    return 0;
}
