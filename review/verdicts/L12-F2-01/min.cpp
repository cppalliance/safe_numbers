// L12-F2-01 validator minimization (independent of the finding's repro.cpp and of the harness oracles).
//
// C.FLOAT.SNAN.1: a signaling NaN operand of f32 / f64 is reported as invalid_op
// ("Invalid operation ..." / error_kind::invalid_operation), never as nan_op.
//
// Operands are built with memcpy from literal bit patterns and the stored bits are read back
// with memcpy before each operation, so the test side never returns a float by value.
// Exit 0: contract holds. Exit 1: violated. Exit 2: setup problem.

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/overflow_policy.hpp>
#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

namespace {

int g_calls {};
error_kind g_kind {};

struct record
{
    template <typename B>
    constexpr auto on_error(const error_kind kind, const B fallback, const char*) const noexcept -> B
    {
        if (!std::is_constant_evaluated())
        {
            ++g_calls;
            g_kind = kind;
        }
        return fallback;
    }
};

} // namespace

int main()
{
    std::printf("pointer bits %d, FLT_EVAL_METHOD %d\n", static_cast<int>(sizeof(void*) * 8), static_cast<int>(FLT_EVAL_METHOD));

    // binary32 sNaN: exponent all ones, quiet bit (bit 22) clear, payload 1
    const std::uint32_t snan32 {0x7f800001U};
    // binary64 sNaN: exponent all ones, quiet bit (bit 51) clear, payload 1
    const std::uint64_t snan64 {0x7ff0000000000001ULL};

    float raw32 {};
    double raw64 {};
    std::memcpy(&raw32, &snan32, sizeof(raw32));
    std::memcpy(&raw64, &snan64, sizeof(raw64));

    const f32 a {raw32};
    const f32 one32 {1.0F};
    const basic_f64<record> b {raw64};
    const basic_f64<record> one64 {1.0};

    std::uint32_t a_bits {};
    std::uint64_t b_bits {};
    std::memcpy(&a_bits, &a, sizeof(a_bits));
    std::memcpy(&b_bits, &b, sizeof(b_bits));
    if (a_bits != 0x7f800001U || b_bits != 0x7ff0000000000001ULL)
    {
        std::printf("SETUP: the safe objects do not hold the signaling patterns\n");
        return 2;
    }

    int bad {};

    // Throwing type: the message names the category
    std::string what {"(no exception)"};
    try
    {
        static_cast<void>(a + one32);
    }
    catch (const std::domain_error& e)
    {
        what = e.what();
    }
    if (what != "Invalid operation (IEEE 754-2008 section 7.2) detected in f32 addition")
    {
        std::printf("VIOLATION: f32{sNaN 0x7f800001} + f32{1.0f}: what() = \"%s\"\n", what.c_str());
        ++bad;
    }

    // Handler type: the kind names the category
    g_calls = 0;
    static_cast<void>(one64 * b);
    if (g_calls != 1 || g_kind != error_kind::invalid_operation)
    {
        std::printf("VIOLATION: basic_f64<H>{1.0} * basic_f64<H>{sNaN 0x7ff0000000000001}: on_error calls %d, kind is %s\n",
                    g_calls,
                    g_kind == error_kind::nan_operation ? "nan_operation" :
                    g_kind == error_kind::invalid_operation ? "invalid_operation" : "another kind");
        ++bad;
    }

    // Control: a quiet NaN (0x7fc00000) must be the other category, so the two are told apart
    const std::uint32_t qnan32 {0x7fc00000U};
    float rawq {};
    std::memcpy(&rawq, &qnan32, sizeof(rawq));
    const f32 q {rawq};
    std::string qwhat {"(no exception)"};
    try
    {
        static_cast<void>(q + one32);
    }
    catch (const std::domain_error& e)
    {
        qwhat = e.what();
    }
    if (qwhat != "Operation with NAN detected in f32 addition")
    {
        std::printf("SETUP: quiet NaN control gave \"%s\"\n", qwhat.c_str());
        return 2;
    }

    if (bad != 0)
    {
        return 1;
    }
    std::printf("ok: signaling operands reported as invalid operation\n");
    return 0;
}
