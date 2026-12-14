// Probe: is a signaling NaN operand of f32 / f64 reported as invalid_operation (C.FLOAT.SNAN.1)?
// No float or double is returned by value on the test side: operands are built with memcpy.
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/overflow_policy.hpp>
#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <type_traits>

using namespace boost::safe_numbers;

struct rec
{
    static inline int calls {};
    static inline error_kind kind {};
    static inline const char* msg {""};
};

struct handler
{
    template <typename B>
    constexpr auto on_error(const error_kind k, const B fallback, const char* const m) const noexcept -> B
    {
        if (!std::is_constant_evaluated())
        {
            ++rec::calls;
            rec::kind = k;
            rec::msg = m;
        }
        return fallback;
    }
};

static const char* kind_name(const error_kind k)
{
    switch (k)
    {
        case error_kind::overflow: return "overflow";
        case error_kind::underflow: return "underflow";
        case error_kind::divide_by_zero: return "divide_by_zero";
        case error_kind::nan_operation: return "nan_operation";
        case error_kind::invalid_operation: return "invalid_operation";
        default: return "?";
    }
}

template <typename Safe, typename Bits>
static bool still_signaling(const Safe& x, const Bits expect)
{
    Bits now {};
    std::memcpy(&now, &x, sizeof(now));
    return now == expect;
}

template <typename Safe, typename HSafe, typename B, typename Bits>
static int run(const char* name, const Bits snan_bits, const Bits one_bits)
{
    static_assert(std::is_trivially_copyable_v<Safe> && sizeof(Safe) == sizeof(Bits));
    static_assert(std::is_trivially_copyable_v<HSafe> && sizeof(HSafe) == sizeof(Bits));
    int bad {};
    for (int op {}; op < 4; ++op)
    {
        for (int pos {}; pos < 2; ++pos)
        {
            B raw_s {};
            B raw_1 {};
            std::memcpy(&raw_s, &snan_bits, sizeof(raw_s));
            std::memcpy(&raw_1, &one_bits, sizeof(raw_1));
            const HSafe hs {raw_s};
            const HSafe h1 {raw_1};
            const Safe ts {raw_s};
            const Safe t1 {raw_1};
            if (!still_signaling(hs, snan_bits) || !still_signaling(ts, snan_bits))
            {
                std::printf("SETUP: %s operand is not signaling after construction\n", name);
                return 100;
            }
            rec::calls = 0;
            const HSafe& a {pos == 0 ? hs : h1};
            const HSafe& b {pos == 0 ? h1 : hs};
            switch (op)
            {
                case 0: static_cast<void>(a + b); break;
                case 1: static_cast<void>(a - b); break;
                case 2: static_cast<void>(a * b); break;
                default: static_cast<void>(a / b); break;
            }
            const bool hok {rec::calls == 1 && rec::kind == error_kind::invalid_operation};
            std::string what {"(no exception)"};
            const Safe& ta {pos == 0 ? ts : t1};
            const Safe& tb {pos == 0 ? t1 : ts};
            try
            {
                switch (op)
                {
                    case 0: static_cast<void>(ta + tb); break;
                    case 1: static_cast<void>(ta - tb); break;
                    case 2: static_cast<void>(ta * tb); break;
                    default: static_cast<void>(ta / tb); break;
                }
            }
            catch (const std::domain_error& e)
            {
                what = e.what();
            }
            catch (const std::exception& e)
            {
                what = std::string {"other exception: "} + e.what();
            }
            const bool tok {what.rfind("Invalid operation", 0) == 0};
            if (!hok || !tok)
            {
                ++bad;
                std::printf("VIOLATION: %s op %c, signaling operand %s: handler calls=%d kind=%s msg=\"%s\"; throwing type: \"%s\"\n",
                            name, "+-*/"[op], pos == 0 ? "lhs" : "rhs", rec::calls, kind_name(rec::kind), rec::msg, what.c_str());
            }
        }
    }
    return bad;
}

int main()
{
    std::printf("FLT_EVAL_METHOD=%d\n", static_cast<int>(FLT_EVAL_METHOD));
    int bad {};
    bad += run<f32, basic_f32<handler>, float, std::uint32_t>("f32", 0x7f800001U, 0x3f800000U);
    bad += run<f32, basic_f32<handler>, float, std::uint32_t>("f32(neg payload)", 0xffa00000U, 0x3f800000U);
    bad += run<f64, basic_f64<handler>, double, std::uint64_t>("f64", 0x7ff0000000000001ULL, 0x3ff0000000000000ULL);
    std::printf("%s (%d)\n", bad == 0 ? "ok" : "bad", bad);
    return bad == 0 ? 0 : 1;
}
