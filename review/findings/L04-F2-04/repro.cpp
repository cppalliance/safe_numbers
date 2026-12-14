// L04-F2-04: shr<overflow_policy::widen> compiles, although it must be a compile error, and
// runs into BOOST_SAFE_NUMBERS_UNREACHABLE (undefined behavior) when the shift count is at
// least the width of the type.
//
// Build modes of this one TU (see run.sh):
//   (no macro)            uses shr<widen> and probes which calls are constant expressions. That
//                         this mode builds at all is the first violation.
//   -DSN_CONSTANT_SIDE    one constexpr initializer; run.sh reads the compiler's reason.
//   -DSN_RUNTIME_SIDE     the call with runtime operands; run only in the UBSan configs.

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;
using P = overflow_policy;

#if defined(SN_CONSTANT_SIDE)

constexpr auto r {shr<P::widen>(u8 {1}, u8 {8})};

int main()
{
    return 0;
}

#elif defined(SN_RUNTIME_SIDE)

int main()
{
    const u8 a {sn::opaque(std::uint8_t {1})};
    const u8 b {sn::opaque(std::uint8_t {8})};
    std::printf("calling shr<overflow_policy::widen>(u8{1}, u8{8}) with runtime operands\n");
    std::fflush(stdout);
    const auto res {shr<P::widen>(a, b)};
    std::printf("returned without a sanitizer report (size of the result %zu)\n", sizeof(res));
    return 0;
}

#else

int main()
{
    int violations {};

    // (a) the call must not compile; this program was built with it
    const auto ok {shr<P::widen>(u8 {sn::opaque(std::uint8_t {64})}, u8 {sn::opaque(std::uint8_t {3})})};
    ++violations;
    std::printf("VIOLATION: shr<overflow_policy::widen>(u8{64}, u8{3}) compiles and returns %u\n",
                static_cast<unsigned>(static_cast<std::uint8_t>(ok)));

    // with a count of at least the width the call does not complete in constant evaluation
    #define CHECK(call)                                                                          \
        if (!SN_IS_CONSTANT(call))                                                               \
        {                                                                                        \
            ++violations;                                                                        \
            std::printf("VIOLATION: %s is not a constant expression: constant evaluation stops in the call\n", #call); \
        }

    CHECK(shr<P::widen>(u8 {1}, u8 {8}));
    CHECK(shr<P::widen>(u8 {255}, u8 {200}));
    CHECK(shr<P::widen>(u16 {1}, u16 {16}));
    CHECK(shr<P::widen>(u32 {1U}, u32 {32U}));
    CHECK(shr<P::widen>(u64 {1U}, u64 {64U}));
    CHECK(shr<P::widen>(u128 {boost::int128::uint128 {1U}}, u128 {boost::int128::uint128 {128U}}));
    #undef CHECK

    const bool control {SN_IS_CONSTANT(shr<P::widen>(u8 {1}, u8 {7})) && SN_IS_CONSTANT(shr<P::widen>(u64 {1U}, u64 {63U}))};
    std::printf("counts below the width are constant expressions: %s\n", control ? "yes" : "no");
    return violations != 0 ? 1 : 0;
}

#endif
