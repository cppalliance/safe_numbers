// L07-F1-02: the _f32 and _f64 literals round the token twice (to long double, then to the
// target type), so the result can be one ulp away from the float or double nearest to the token.
//
// Each expected value below is the token correctly rounded to the target format (round to
// nearest, ties to even), computed with exact rational arithmetic outside this program. The
// builtin literal with the same token (suffix f, or no suffix) is checked against it as well.
//
// Which tokens are affected depends on the format of long double:
//   53-bit significand (arm64 macOS, MSVC): the _f32 tokens below;
//   64-bit significand (x86 and x86-64 Linux, macOS Intel): the _f64 tokens below.

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/literals.hpp>
#include <bit>
#include <cfloat>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

static int violations {0};
static int oracle_errors {0};

static void check32(const char* token, const f32 lit, const float builtin, const std::uint32_t expected_bits)
{
    const auto got {std::bit_cast<std::uint32_t>(static_cast<float>(lit))};
    if (std::bit_cast<std::uint32_t>(builtin) != expected_bits)
    {
        ++oracle_errors;
        std::printf("setup error: builtin literal %sf is not the expected value\n", token);
    }
    if (got != expected_bits)
    {
        ++violations;
        std::printf("VIOLATION: %s_f32 is %a (bits 0x%08x); the float nearest to the token is %a (bits 0x%08x), which is what %sf gives\n",
                    token, static_cast<double>(static_cast<float>(lit)), static_cast<unsigned>(got),
                    static_cast<double>(std::bit_cast<float>(expected_bits)), static_cast<unsigned>(expected_bits), token);
    }
}

static void check64(const char* token, const f64 lit, const double builtin, const double expected)
{
    const auto got {std::bit_cast<std::uint64_t>(static_cast<double>(lit))};
    const auto want {std::bit_cast<std::uint64_t>(expected)};
    if (std::bit_cast<std::uint64_t>(builtin) != want)
    {
        ++oracle_errors;
        std::printf("setup error: builtin literal %s is not the expected value\n", token);
    }
    if (got != want)
    {
        ++violations;
        std::printf("VIOLATION: %s_f64 is %a; the double nearest to the token is %a, which is what the literal %s gives\n",
                    token, static_cast<double>(lit), expected, token);
    }
}

#define CHECK32(TOK, BITS) check32(#TOK, TOK##_f32, TOK##f, BITS)
#define CHECK64(TOK, EXPECTED) check64(#TOK, TOK##_f64, TOK, EXPECTED)

int main()
{
    std::printf("long double significand: %d bits\n", LDBL_MANT_DIG);

    // Controls: exact for every long double format
    CHECK32(1.5, 0x3fc00000U);
    CHECK32(0.1, 0x3dcccccdU);
    CHECK64(0.1, 0x1.999999999999ap-4);
    CHECK64(2.718281828459045, 0x1.5bf0a8b145769p+1);
    const auto controls_failed {violations};

    // Tokens within 2^-53 (relative) of the midpoint of two adjacent floats
    CHECK32(1.0000000596046448, 0x3f800001U);    // just above 1 + 2^-24
    CHECK32(1.0000001788139343, 0x3f800001U);    // just below 1 + 3 * 2^-24
    CHECK32(0.50000002980232239, 0x3f000001U);   // just above 1/2 + 2^-25
    CHECK32(3.0000001192092896, 0x40400001U);    // just above 3 + 2^-23
    CHECK32(16777217.000000001, 0x4b800001U);    // just above 2^24 + 1

    // Six-digit tokens whose 64-bit rounding falls on the midpoint of two adjacent doubles
    CHECK64(0.939637, 0x1.e11819d2391d5p-1);
    CHECK64(0.374889, 0x1.7fe2e6ea85447p-2);
    CHECK64(0.575988, 0x1.26e7e62dc6e2bp-1);
    CHECK64(0.580262, 0x1.291819d2391d5p-1);
    CHECK64(0.484486, 0x1.f01d19157abb9p-2);
    CHECK64(0.152878, 0x1.391819d2391d5p-3);
    CHECK64(0.459869, 0x1.d6e7e62dc6e2bp-2);
    CHECK64(0.242243, 0x1.f01d19157abb9p-3);

    std::printf("%d violation(s), %d of them in the controls\n", violations, controls_failed);
    if (oracle_errors != 0)
    {
        return 2;
    }
    return violations == 0 ? 0 : 1;
}
