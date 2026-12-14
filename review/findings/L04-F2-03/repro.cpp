// L04-F2-03: shl<overflow_policy::widen> runs into BOOST_SAFE_NUMBERS_UNREACHABLE (undefined
// behavior) when the operands are in the left-shift error set of C.UINT.SHL.1.
//
// Three build modes of this one TU (see run.sh):
//   (no macro)            probes: is each call a constant expression? Constant evaluation rejects
//                         undefined behavior, so a call that is not constant did not complete.
//   -DSN_CONSTANT_SIDE    one constexpr initializer; run.sh reads the compiler's reason.
//   -DSN_RUNTIME_SIDE     the call with runtime operands. run.sh runs it only in the UBSan
//                         configs, where reaching the marker is trapped.

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;
using P = overflow_policy;

#if defined(SN_CONSTANT_SIDE)

constexpr auto r {shl<P::widen>(u8 {1}, u8 {7})};

int main()
{
    return 0;
}

#elif defined(SN_RUNTIME_SIDE)

int main()
{
    const u8 a {sn::opaque(std::uint8_t {1})};
    const u8 b {sn::opaque(std::uint8_t {7})};
    std::printf("calling shl<overflow_policy::widen>(u8{1}, u8{7}) with runtime operands\n");
    std::fflush(stdout);
    const auto res {shl<P::widen>(a, b)};
    std::printf("returned without a sanitizer report (size of the result %zu)\n", sizeof(res));
    return 0;
}

#else

int main()
{
    int violations {};
    int setup {};

    // Controls: outside the error set (bit_width(lhs) + rhs < N) the call is a constant expression
    if (!SN_IS_CONSTANT(shl<P::widen>(u8 {1}, u8 {1})) || !SN_IS_CONSTANT(shl<P::widen>(u8 {1}, u8 {6})) ||
        !SN_IS_CONSTANT(shl<P::widen>(u32 {1U}, u32 {30U})) || !SN_IS_CONSTANT(shl<P::widen>(u64 {0U}, u64 {63U})))
    {
        std::printf("SETUP: a control call of shl<widen> is not a constant expression\n");
        ++setup;
    }

    #define CHECK(call, note)                                                                    \
        if (!SN_IS_CONSTANT(call))                                                               \
        {                                                                                        \
            ++violations;                                                                        \
            std::printf("VIOLATION: %s is not a constant expression: constant evaluation stops in the call (%s)\n", #call, note); \
        }

    CHECK(shl<P::widen>(u8 {1}, u8 {7}), "exact result 128");
    CHECK(shl<P::widen>(u8 {3}, u8 {7}), "exact result 384");
    CHECK(shl<P::widen>(u8 {128}, u8 {0}), "exact result 128");
    CHECK(shl<P::widen>(u8 {1}, u8 {200}), "shift count above the width");
    CHECK(shl<P::widen>(u16 {1}, u16 {15}), "exact result 32768");
    CHECK(shl<P::widen>(u32 {1U}, u32 {31U}), "exact result 2^31");
    CHECK(shl<P::widen>(u64 {1U}, u64 {63U}), "exact result 2^63");
    #undef CHECK

    if (setup != 0)
    {
        return 2;
    }
    std::printf("%d of 7 calls of shl<overflow_policy::widen> in the C.UINT.SHL.1 error set do not complete in constant evaluation\n", violations);
    return violations != 0 ? 1 : 0;
}

#endif
