// L09-F1-01 minimized (validator's own reproducer, no harness headers).
//
// No macro: control. Must build and exit 0. It shows that the unsigned form works,
// that the signed call satisfies the declared constraint, and that every signed
// operator div_ceil needs other than XOR works on the same operands.
//
// -DSN_SIGNED=1: div_ceil(i32{7}, i32{2}), contract value 4.
// -DSN_SIGNED=2: next_multiple_of(i32{7}, i32{2}), contract value 8.
// -DSN_SIGNED=3: div_ceil on bounded_int<-100, 100>, contract value 4.
// The contract (C.UTIL.DIVCEIL.1 (d)) requires each of these to build and exit 0.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

using bint = bounded_int<-100, 100>;

// The declarations accept signed operands: the constraint is satisfied.
static_assert(requires (i32 a, i32 b) { div_ceil(a, b); });
static_assert(requires (i32 a, i32 b) { next_multiple_of(a, b); });
static_assert(requires (bint a, bint b) { div_ceil(a, b); });

int main()
{
    auto bad {0};

    // Unsigned control: ceil(7 / 2) == 4, smallest multiple of 2 that is >= 7 is 8
    if (!(div_ceil(u32{7U}, u32{2U}) == u32{4U}))
    {
        std::printf("control failed: div_ceil(u32 7, u32 2)\n");
        bad = 2;
    }
    if (!(next_multiple_of(u32{7U}, u32{2U}) == u32{8U}))
    {
        std::printf("control failed: next_multiple_of(u32 7, u32 2)\n");
        bad = 2;
    }

    // Signed control: the quotient and remainder that div_ceil computes first
    if (!(i32{7} / i32{2} == i32{3}) || !(i32{7} % i32{2} == i32{1}))
    {
        std::printf("control failed: i32 7 / 2 or 7 %% 2\n");
        bad = 2;
    }
    if (!(bint{std::int8_t{7}} / bint{std::int8_t{2}} == bint{std::int8_t{3}}))
    {
        std::printf("control failed: bounded_int 7 / 2\n");
        bad = 2;
    }

#if defined(SN_SIGNED) && SN_SIGNED == 1
    if (!(div_ceil(i32{7}, i32{2}) == i32{4}))
    {
        std::printf("VIOLATION: div_ceil(i32 7, i32 2) != 4\n");
        bad = 1;
    }
#elif defined(SN_SIGNED) && SN_SIGNED == 2
    if (!(next_multiple_of(i32{7}, i32{2}) == i32{8}))
    {
        std::printf("VIOLATION: next_multiple_of(i32 7, i32 2) != 8\n");
        bad = 1;
    }
#elif defined(SN_SIGNED) && SN_SIGNED == 3
    if (!(div_ceil(bint{std::int8_t{7}}, bint{std::int8_t{2}}) == bint{std::int8_t{4}}))
    {
        std::printf("VIOLATION: div_ceil(bounded_int 7, bounded_int 2) != 4\n");
        bad = 1;
    }
#endif

    if (bad == 0)
    {
        std::printf("ok\n");
    }
    return bad;
}
