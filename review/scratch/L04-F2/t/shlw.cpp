// H16: shl<widen> / shr<widen> (D-14) in constant evaluation.
#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <type_traits>

using namespace boost::safe_numbers;
using P = overflow_policy;

int main()
{
    std::printf("shl<widen>(1, 1): constant %d, result type is u8 %d\n", SN_IS_CONSTANT(shl<P::widen>(u8 {1}, u8 {1})) ? 1 : 0,
                std::is_same_v<decltype(shl<P::widen>(u8 {1}, u8 {1})), u8> ? 1 : 0);
    std::printf("shl<widen>(1, 6): constant %d\n", SN_IS_CONSTANT(shl<P::widen>(u8 {1}, u8 {6})) ? 1 : 0);
    std::printf("shl<widen>(1, 7): constant %d (exact result 128 fits u8 and u16)\n", SN_IS_CONSTANT(shl<P::widen>(u8 {1}, u8 {7})) ? 1 : 0);
    std::printf("shl<widen>(3, 7): constant %d (exact result 384 fits u16)\n", SN_IS_CONSTANT(shl<P::widen>(u8 {3}, u8 {7})) ? 1 : 0);
    std::printf("shl<widen>(1, 200): constant %d\n", SN_IS_CONSTANT(shl<P::widen>(u8 {1}, u8 {200})) ? 1 : 0);
    std::printf("shr<widen>(1, 1): constant %d\n", SN_IS_CONSTANT(shr<P::widen>(u8 {1}, u8 {1})) ? 1 : 0);
    std::printf("shr<widen>(1, 200): constant %d\n", SN_IS_CONSTANT(shr<P::widen>(u8 {1}, u8 {200})) ? 1 : 0);
    #ifdef SN_RUN
    const auto r {shl<P::widen>(u8 {sn::opaque(std::uint8_t {1})}, u8 {sn::opaque(std::uint8_t {7})})};
    std::printf("runtime shl<widen>(1, 7) = %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
    #endif
    return 0;
}
