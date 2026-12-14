// L04-F3-02: rotl(x, INT_MIN) and rotr(x, INT_MIN) negate the count inside Boost.Core
// (u8 to u64) and Boost.Int128 (u128), which is a signed overflow.
//
// std::rotl(x, s) and std::rotr(x, s) are defined for every int s: with r = s % N they return x
// when r == 0, and INT_MIN % N == 0 for N = 8, 16, 32, 64, 128. So the expected result is x.
//
// Part 1, constant evaluation: constant evaluation rejects core-language undefined behavior, so a
//         call that is not a constant expression did not complete.
// Part 2, runtime: each call runs in a forked child with operands the optimizer cannot see, so a
//         sanitizer report ends the child only.
//
// The reproducer itself performs no undefined operation: it only calls rotl and rotr.
//
// Built with -DSN_CONSTANT_SIDE this TU is one constexpr initializer of rotl(u32{0x12}, INT_MIN),
// so that run.sh can show the compiler's reason for rejecting it.

#if defined(SN_CONSTANT_SIDE)

#include <boost/safe_numbers.hpp>
#include <climits>
#include <cstdint>

using namespace boost::safe_numbers;

constexpr auto r {rotl(u32 {0x12U}, INT_MIN)};

int main()
{
    return static_cast<std::uint32_t>(r) == 0x12U ? 0 : 1;
}

#else

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <bit>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <string>

using namespace boost::safe_numbers;

static int violations {};
static int setup {};

#define CE_CHECK(call)                                                                                    \
    if (!SN_IS_CONSTANT(call))                                                                            \
    {                                                                                                     \
        ++violations;                                                                                     \
        std::printf("VIOLATION: constant evaluation: " #call " is not a constant expression\n");          \
    }

template <class F>
void rt_check(const char* call, F f)
{
    const auto r {sn::run_in_child([&f]
    {
        std::printf("%s\n", f() ? "equal" : "different");
    })};
    const std::string first {r.out.substr(0, r.out.find('\n'))};
    if (r.how == sn::child_end::signaled)
    {
        ++violations;
        std::printf("VIOLATION: runtime: %s is terminated by signal %d: %s\n", call, r.sig, first.c_str());
    }
    else if (r.how != sn::child_end::returned)
    {
        ++setup;
        std::printf("SETUP: runtime: %s: child ended as %s\n", call, r.describe().c_str());
    }
    else if (first != "equal")
    {
        ++violations;
        std::printf("VIOLATION: runtime: %s differs from the std:: function\n", call);
    }
    else
    {
        std::printf("ok: runtime: %s equals the std:: function\n", call);
    }
}

template <class T, class B>
void rt_pair(const char* name)
{
    const std::string l {std::string {"rotl("} + name + "{0x12}, INT_MIN)"};
    const std::string r {std::string {"rotr("} + name + "{0x12}, INT_MIN)"};
    rt_check(l.c_str(), []
    {
        const B x {sn::opaque(static_cast<B>(0x12))};
        const int s {sn::opaque(INT_MIN)};
        return static_cast<B>(rotl(T {x}, s)) == std::rotl(x, s);
    });
    rt_check(r.c_str(), []
    {
        const B x {sn::opaque(static_cast<B>(0x12))};
        const int s {sn::opaque(INT_MIN)};
        return static_cast<B>(rotr(T {x}, s)) == std::rotr(x, s);
    });
}

int main()
{
    // Controls: the std:: functions are constant expressions for INT_MIN, and the library
    // functions are for every other count tried, including INT_MIN + 1, INT_MAX and -128
    if (!SN_IS_CONSTANT(std::rotl(std::uint32_t {0x12U}, INT_MIN)) || !SN_IS_CONSTANT(std::rotr(std::uint8_t {0x12U}, INT_MIN)) ||
        !SN_IS_CONSTANT(std::rotl(std::uint64_t {0x12U}, INT_MIN)) ||
        !SN_IS_CONSTANT(rotl(u32 {0x12U}, INT_MIN + 1)) || !SN_IS_CONSTANT(rotr(u32 {0x12U}, INT_MIN + 1)) ||
        !SN_IS_CONSTANT(rotl(u8 {0x12U}, INT_MAX)) || !SN_IS_CONSTANT(rotr(u64 {0x12U}, -128)) ||
        !SN_IS_CONSTANT(rotl(u128 {boost::int128::uint128 {1U, 2U}}, INT_MIN + 1)) ||
        SN_IS_CONSTANT(u32 {1U} / u32 {0U}))
    {
        ++setup;
        std::printf("SETUP: a control of the constant-evaluation probe failed\n");
    }
    static_assert(std::rotl(std::uint32_t {0x12U}, INT_MIN) == 0x12U && std::rotr(std::uint16_t {0x12U}, INT_MIN) == 0x12U);

    CE_CHECK(rotl(u8 {0x12U}, INT_MIN))
    CE_CHECK(rotr(u8 {0x12U}, INT_MIN))
    CE_CHECK(rotl(u16 {0x12U}, INT_MIN))
    CE_CHECK(rotr(u16 {0x12U}, INT_MIN))
    CE_CHECK(rotl(u32 {0x12U}, INT_MIN))
    CE_CHECK(rotr(u32 {0x12U}, INT_MIN))
    CE_CHECK(rotl(u64 {0x12U}, INT_MIN))
    CE_CHECK(rotr(u64 {0x12U}, INT_MIN))
    CE_CHECK(rotl(u128 {boost::int128::uint128 {1U, 2U}}, INT_MIN))
    CE_CHECK(rotr(u128 {boost::int128::uint128 {1U, 2U}}, INT_MIN))
    CE_CHECK(rotl(sat_u32 {0x12U}, INT_MIN))
    CE_CHECK(rotr(strict_u64 {0x12U}, INT_MIN))
    std::fflush(stdout);

    rt_pair<u8, std::uint8_t>("u8");
    rt_pair<u16, std::uint16_t>("u16");
    rt_pair<u32, std::uint32_t>("u32");
    rt_pair<u64, std::uint64_t>("u64");
    rt_check("rotl(u128{2^64 + 2}, INT_MIN)", []
    {
        const u128 x {sn::opaque(boost::int128::uint128 {1U, 2U})};
        return rotl(x, sn::opaque(INT_MIN)) == x;
    });
    rt_check("rotr(u128{2^64 + 2}, INT_MIN)", []
    {
        const u128 x {sn::opaque(boost::int128::uint128 {1U, 2U})};
        return rotr(x, sn::opaque(INT_MIN)) == x;
    });
    rt_check("control rotl(u32{0x12}, INT_MIN + 1)", []
    {
        const std::uint32_t x {sn::opaque(std::uint32_t {0x12U})};
        const int s {sn::opaque(INT_MIN + 1)};
        return static_cast<std::uint32_t>(rotl(u32 {x}, s)) == std::rotl(x, s);
    });

    if (setup != 0)
    {
        return 2;
    }
    std::printf("%d violation(s)\n", violations);
    return violations == 0 ? 0 : 1;
}

#endif // SN_CONSTANT_SIDE
