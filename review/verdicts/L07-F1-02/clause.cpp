// L07-F1-02 validator: does the library satisfy C.CONV.LIT.4 as it is written?
// The clause's oracle is the long double value of the token narrowed to the target type.
// Returns 1 when any literal differs from that oracle, 0 when the clause holds.

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/literals.hpp>
#include <bit>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

static int mismatches {0};

static void same32(const char* token, const f32 lit, const long double as_ld)
{
    const auto got {std::bit_cast<std::uint32_t>(static_cast<float>(lit))};
    const auto want {std::bit_cast<std::uint32_t>(static_cast<float>(as_ld))};
    if (got != want)
    {
        ++mismatches;
        std::printf("CLAUSE MISMATCH: %s_f32 bits 0x%08x, static_cast<float>(%sL) bits 0x%08x\n", token,
                    static_cast<unsigned>(got), token, static_cast<unsigned>(want));
    }
}

static void same64(const char* token, const f64 lit, const long double as_ld)
{
    const auto got {std::bit_cast<std::uint64_t>(static_cast<double>(lit))};
    const auto want {std::bit_cast<std::uint64_t>(static_cast<double>(as_ld))};
    if (got != want)
    {
        ++mismatches;
        std::printf("CLAUSE MISMATCH: %s_f64 is %a, static_cast<double>(%sL) is %a\n", token,
                    static_cast<double>(lit), token, static_cast<double>(as_ld));
    }
}

#define SAME32(TOK) same32(#TOK, TOK##_f32, TOK##L)
#define SAME64(TOK) same64(#TOK, TOK##_f64, TOK##L)

int main()
{
    SAME32(1.5);
    SAME32(0.1);
    SAME32(1.0000000596046448);
    SAME32(1.0000001788139343);
    SAME32(0.50000002980232239);
    SAME32(3.0000001192092896);
    SAME32(16777217.000000001);
    SAME64(0.1);
    SAME64(2.718281828459045);
    SAME64(0.939637);
    SAME64(0.374889);
    SAME64(0.575988);
    SAME64(0.580262);
    SAME64(0.484486);
    SAME64(0.152878);
    SAME64(0.459869);
    SAME64(0.242243);
    std::printf("%d literal(s) differ from the long double value narrowed to the target\n", mismatches);
    return mismatches == 0 ? 0 : 1;
}
