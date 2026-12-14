// Compile-time proof of the constant-evaluability probe for any compiler: the TU builds only if
// both probe forms give the known answers and the planted well-formedness probe does not.

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"

using namespace boost::safe_numbers;

template <auto F>
concept bad_probe = requires { F(); };
#define SN_BAD_IS_CONSTANT(...) (bad_probe<[] { return (__VA_ARGS__); }>)

#define SN_PROBE_KNOWN(P)                                                                                              \
    ((P(u8 {1} + u8 {1})) && !(P(u8 {255} + u8 {1})) && (P(sat_u8 {255} + sat_u8 {1})) &&                              \
     !(P(strict_u8 {255} + strict_u8 {1})) && !(P(u8 {1} / u8 {0})) && (P(checked_div(u8 {1}, u8 {0}))))

static_assert(SN_PROBE_KNOWN(SN_IS_CONSTANT));
static_assert(SN_PROBE_KNOWN(SN_IS_CONSTANT_SFINAE));
static_assert(!SN_PROBE_KNOWN(SN_BAD_IS_CONSTANT));

int main()
{
    return 0;
}
