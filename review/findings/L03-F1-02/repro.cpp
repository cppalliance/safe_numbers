// L03-F1-02: an integer literal token of 2^64 or more with a _u8 ... _u64 or _i8 ... _i64 suffix.
//
// C.CONV.LIT.1 / C.CONV.LIT.2: the literal returns the value when it is <= the target maximum
// and throws std::overflow_error otherwise; in a constant expression the error is a compile
// error. A compiler that rejects the token outright also satisfies the clauses (run.sh treats
// that build error as "contract holds").
//
// The expected value is the token read as a decimal number by cpp_int.

#include <boost/safe_numbers/literals.hpp>
#include "oracle/adapt.hpp"
#include "oracle/constexpr_probe.hpp"
#include <cstdio>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
namespace so = sn::oracle;

namespace
{

int violations {0};

template <class F>
void row(const char* token, const char* suffix, const bool is_constant, F f)
{
    const so::big language_value {token};
    try
    {
        const auto v {f()};
        const so::big got {so::to_z(v)};
        if (got != language_value)
        {
            ++violations;
            std::printf("VIOLATION: %s%s returns %s with no exception; the token's value is %s%s\n",
                        token, suffix, got.str().c_str(), token,
                        is_constant ? "; the literal is also accepted as a constant expression" : "");
        }
    }
    catch (const std::overflow_error&)
    {
        // The documented response to an out-of-range literal
    }
}

} // namespace

#define SN_ROW(TOKEN, SUFFIX) row(#TOKEN, #SUFFIX, SN_IS_CONSTANT(TOKEN##SUFFIX), [] { return TOKEN##SUFFIX; })

int main()
{
    // Controls: in range, and out of range below 2^64 (must throw std::overflow_error)
    SN_ROW(255, _u8);
    SN_ROW(256, _u8);
    SN_ROW(18446744073709551615, _u64);
    SN_ROW(18446744073709551615, _u32);
    SN_ROW(9223372036854775807, _i64);
    SN_ROW(9223372036854775808, _i64);

    // 2^64 + 255, 2^64 and 2^64 + 1
    SN_ROW(18446744073709551871, _u8);
    SN_ROW(18446744073709551616, _u8);
    SN_ROW(18446744073709551616, _u16);
    SN_ROW(18446744073709551616, _u32);
    SN_ROW(18446744073709551616, _u64);
    SN_ROW(18446744073709551617, _i8);
    SN_ROW(18446744073709551617, _i16);
    SN_ROW(18446744073709551617, _i32);
    SN_ROW(18446744073709551617, _i64);

    // 2^128 + 7
    SN_ROW(340282366920938463463374607431768211463, _u8);

    if (violations != 0)
    {
        std::printf("%d violations\n", violations);
        return 1;
    }

    std::printf("ok\n");
    return 0;
}
