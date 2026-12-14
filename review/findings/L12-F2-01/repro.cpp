// L12-F2-01: a signaling NaN operand of f32 / f64 must be reported as invalid_operation
// ("Invalid operation ..."), never as nan_operation ("Operation with NAN ...") (C.FLOAT.SNAN.1).
//
// Nothing on the test side returns a float or double by value: operands are written with
// memcpy, and the stored bits are read back with memcpy immediately before each operation.
// Prints "VIOLATION: ..." and returns 1 when a signaling operand is reported as another kind.
// Returns 2 when the setup or the quiet NaN control does not hold.
//
// Two informational modes show the mechanism; both print lines and return 0:
//   -DSN_BARE_ONLY  no library header: what a float or double returned or passed by value keeps
//   -DSN_CONV_BITS  what the conversion operator of f32 / f64 returns for a stored signaling NaN

#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>

#ifdef SN_BARE_ONLY

// External linkage on purpose: the compiler must use the platform calling convention
[[gnu::noinline]] auto sn_return_float(const float* const p) -> float
{
    return *p;
}

[[gnu::noinline]] auto sn_return_double(const double* const p) -> double
{
    return *p;
}

[[gnu::noinline]] auto sn_pass_float(const float value, std::uint32_t* const out) -> void
{
    std::memcpy(out, &value, sizeof(value));
}

int main()
{
    const std::uint32_t float_bits {0x7f800001U};
    const std::uint64_t double_bits {0x7ff0000000000001ULL};
    float f {};
    double d {};
    std::memcpy(&f, &float_bits, sizeof(f));
    std::memcpy(&d, &double_bits, sizeof(d));

    const float fr {sn_return_float(&f)};
    const double dr {sn_return_double(&d)};
    std::uint32_t fr_bits {};
    std::uint64_t dr_bits {};
    std::uint32_t fp_bits {};
    std::memcpy(&fr_bits, &fr, sizeof(fr_bits));
    std::memcpy(&dr_bits, &dr, sizeof(dr_bits));
    sn_pass_float(f, &fp_bits);

    std::printf("BARE: FLT_EVAL_METHOD %d\n", static_cast<int>(FLT_EVAL_METHOD));
    std::printf("BARE: float 0x7f800001 returned by value from a function that is not inlined: 0x%08x\n", static_cast<unsigned>(fr_bits));
    std::printf("BARE: float 0x7f800001 passed by value to a function that is not inlined: 0x%08x\n", static_cast<unsigned>(fp_bits));
    std::printf("BARE: double 0x7ff0000000000001 returned by value from a function that is not inlined: 0x%016llx\n",
                static_cast<unsigned long long>(dr_bits));
    return 0;
}

#else

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/overflow_policy.hpp>
#include <stdexcept>
#include <string>
#include <type_traits>

using namespace boost::safe_numbers;

#ifdef SN_CONV_BITS

int main()
{
    const std::uint32_t float_bits {0x7f800001U};
    const std::uint64_t double_bits {0x7ff0000000000001ULL};
    float f {};
    double d {};
    std::memcpy(&f, &float_bits, sizeof(f));
    std::memcpy(&d, &double_bits, sizeof(d));

    const f32 x {f};
    const f64 y {d};
    std::uint32_t x_stored {};
    std::uint64_t y_stored {};
    std::memcpy(&x_stored, &x, sizeof(x_stored));
    std::memcpy(&y_stored, &y, sizeof(y_stored));

    const float x_out {static_cast<float>(x)};
    const double y_out {static_cast<double>(y)};
    std::uint32_t x_converted {};
    std::uint64_t y_converted {};
    std::memcpy(&x_converted, &x_out, sizeof(x_converted));
    std::memcpy(&y_converted, &y_out, sizeof(y_converted));

    std::printf("CONV: FLT_EVAL_METHOD %d\n", static_cast<int>(FLT_EVAL_METHOD));
    std::printf("CONV: the f32 object holds 0x%08x, static_cast<float> of it gives 0x%08x\n",
                static_cast<unsigned>(x_stored), static_cast<unsigned>(x_converted));
    std::printf("CONV: the f64 object holds 0x%016llx, static_cast<double> of it gives 0x%016llx\n",
                static_cast<unsigned long long>(y_stored), static_cast<unsigned long long>(y_converted));
    return 0;
}

#else

namespace {

int g_calls {};
error_kind g_kind {};
const char* g_msg {""};

// Returns the fallback, as the documented wrapping handler does, and records the call
struct recording
{
    template <typename B>
    constexpr auto on_error(const error_kind kind, const B fallback, const char* const msg) const noexcept -> B
    {
        if (!std::is_constant_evaluated())
        {
            ++g_calls;
            g_kind = kind;
            g_msg = msg;
        }
        return fallback;
    }
};

auto kind_name(const error_kind kind) -> const char*
{
    switch (kind)
    {
        case error_kind::overflow:
            return "overflow";
        case error_kind::underflow:
            return "underflow";
        case error_kind::divide_by_zero:
            return "divide_by_zero";
        case error_kind::nan_operation:
            return "nan_operation";
        case error_kind::invalid_operation:
            return "invalid_operation";
        default:
            return "unknown";
    }
}

constexpr const char* op_names[] {"addition", "subtraction", "multiplication", "division"};
constexpr char op_symbols[] {'+', '-', '*', '/'};

template <typename Safe>
auto apply(const int op, const Safe& lhs, const Safe& rhs) -> void
{
    switch (op)
    {
        case 0:
            static_cast<void>(lhs + rhs);
            break;
        case 1:
            static_cast<void>(lhs - rhs);
            break;
        case 2:
            static_cast<void>(lhs * rhs);
            break;
        default:
            static_cast<void>(lhs / rhs);
            break;
    }
}

template <typename Safe, typename Bits>
auto stored_bits(const Safe& value) -> Bits
{
    Bits bits {};
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

struct tally
{
    int cases {};
    int violations {};
    int setup_failures {};
};

// One NaN pattern in one operand position against 1.0, for the four operators.
// want_signaling selects the expected report: invalid_operation, or nan_operation for the control.
template <typename Throwing, typename Handled, typename Basis, typename Bits>
auto check_pattern(const char* const type_name, const Bits nan_bits, const Bits one_bits,
                   const bool want_signaling, tally& t) -> void
{
    static_assert(std::is_trivially_copyable_v<Throwing> && sizeof(Throwing) == sizeof(Bits));
    static_assert(std::is_trivially_copyable_v<Handled> && sizeof(Handled) == sizeof(Bits));
    static_assert(sizeof(Basis) == sizeof(Bits));

    const auto want_kind {want_signaling ? error_kind::invalid_operation : error_kind::nan_operation};
    const std::string want_prefix {want_signaling ? "Invalid operation (IEEE 754-2008 section 7.2) detected in "
                                                  : "Operation with NAN detected in "};

    for (int op {}; op < 4; ++op)
    {
        for (int position {}; position < 2; ++position)
        {
            Basis raw_nan {};
            Basis raw_one {};
            std::memcpy(&raw_nan, &nan_bits, sizeof(raw_nan));
            std::memcpy(&raw_one, &one_bits, sizeof(raw_one));

            const Handled handled_nan {raw_nan};
            const Handled handled_one {raw_one};
            const Throwing throwing_nan {raw_nan};
            const Throwing throwing_one {raw_one};

            // The safe objects must hold the pattern unchanged right before the operation
            if (stored_bits<Handled, Bits>(handled_nan) != nan_bits || stored_bits<Throwing, Bits>(throwing_nan) != nan_bits)
            {
                ++t.setup_failures;
                std::printf("SETUP: the %s object does not hold the NaN pattern it was constructed from\n", type_name);
                return;
            }

            g_calls = 0;
            g_kind = error_kind {};
            g_msg = "";
            apply(op, position == 0 ? handled_nan : handled_one, position == 0 ? handled_one : handled_nan);
            const auto handler_ok {g_calls == 1 && g_kind == want_kind};

            std::string what {"(no exception)"};
            try
            {
                apply(op, position == 0 ? throwing_nan : throwing_one, position == 0 ? throwing_one : throwing_nan);
            }
            catch (const std::domain_error& e)
            {
                what = e.what();
            }
            catch (const std::exception& e)
            {
                what = std::string {"(another exception type) "} + e.what();
            }
            const auto want_what {want_prefix + type_name + " " + op_names[op]};
            const auto throwing_ok {what == want_what};

            ++t.cases;
            if (handler_ok && throwing_ok)
            {
                continue;
            }

            if (!want_signaling)
            {
                ++t.setup_failures;
                std::printf("SETUP: quiet NaN control failed for %s %c: handler kind %s, what() \"%s\"\n",
                            type_name, op_symbols[op], kind_name(g_kind), what.c_str());
                continue;
            }

            ++t.violations;
            if (t.violations <= 6)
            {
                std::printf("VIOLATION: %s, signaling NaN (bits 0x%llx) as %s operand of %c with 1.0: "
                            "handler called %d time(s) with kind %s and message \"%s\" (expected invalid_operation); "
                            "the throwing type's what() is \"%s\" (expected \"%s\")\n",
                            type_name, static_cast<unsigned long long>(nan_bits), position == 0 ? "left" : "right",
                            op_symbols[op], g_calls, kind_name(g_kind), g_msg, what.c_str(), want_what.c_str());
            }
        }
    }
}

} // namespace

int main()
{
    std::printf("target: %d-bit pointers, FLT_EVAL_METHOD %d\n", static_cast<int>(sizeof(void*) * 8),
                static_cast<int>(FLT_EVAL_METHOD));

    tally signaling {};
    tally control {};

    // binary32: the smallest and the largest signaling payload, and a negative signaling NaN
    for (const std::uint32_t bits : {0x7f800001U, 0x7fbfffffU, 0xffa00000U})
    {
        check_pattern<f32, basic_f32<recording>, float, std::uint32_t>("f32", bits, 0x3f800000U, true, signaling);
    }
    // binary64: the same three kinds of pattern
    for (const std::uint64_t bits : {0x7ff0000000000001ULL, 0x7ff7ffffffffffffULL, 0xfff4000000000000ULL})
    {
        check_pattern<f64, basic_f64<recording>, double, std::uint64_t>("f64", bits, 0x3ff0000000000000ULL, true, signaling);
    }

    // Control: quiet NaNs must be reported as nan_operation, so the test tells the two kinds apart
    check_pattern<f32, basic_f32<recording>, float, std::uint32_t>("f32", 0x7fc00000U, 0x3f800000U, false, control);
    check_pattern<f64, basic_f64<recording>, double, std::uint64_t>("f64", 0x7ff8000000000000ULL, 0x3ff0000000000000ULL, false, control);

    if (signaling.setup_failures != 0 || control.setup_failures != 0)
    {
        return 2;
    }

    if (signaling.violations != 0)
    {
        std::printf("VIOLATION: %d of %d operations with a signaling NaN operand were not reported as invalid_operation "
                    "(FLT_EVAL_METHOD is %d)\n", signaling.violations, signaling.cases, static_cast<int>(FLT_EVAL_METHOD));
        return 1;
    }

    std::printf("ok: %d operations with a signaling NaN operand reported invalid_operation; %d quiet NaN controls reported nan_operation\n",
                signaling.cases, control.cases);
    return 0;
}

#endif // SN_CONV_BITS

#endif // SN_BARE_ONLY
