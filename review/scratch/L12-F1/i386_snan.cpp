// i386 with SSE2 math (FLT_EVAL_METHOD 0): is a signaling operand still seen as signaling by the
// library when the operands are stored into the safe objects by memcpy (no float is passed
// through a function return on the test side)?
#include <boost/safe_numbers/floats.hpp>
#include "oracle/recording_handler.hpp"
#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>

using namespace boost::safe_numbers;

template <class S, class B>
S make(const B bits)
{
    S s {};
    static_assert(sizeof(S) == sizeof(B));
    std::memcpy(&s, &bits, sizeof(B));
    return s; // a class object: returned in memory, not in st(0)
}

const char* kind_name(const error_kind k)
{
    switch (k)
    {
        case error_kind::nan_operation: return "nan_operation";
        case error_kind::invalid_operation: return "invalid_operation";
        default: return "other";
    }
}

int main()
{
    std::printf("FLT_EVAL_METHOD=%d\n", static_cast<int>(FLT_EVAL_METHOD));
    int bad {0};
    {
        using H = basic_f32<sn::recording_handler>;
        const auto a {make<H, std::uint32_t>(0x7f800001U)}; // signaling NaN
        const auto b {make<H, std::uint32_t>(0x3f800000U)}; // 1.0f
        std::uint32_t stored {};
        std::memcpy(&stored, &a, 4);
        sn::reset_record();
        const auto r {a + b};
        (void)r;
        std::printf("f32 handler: stored operand bits 0x%08x, kind %s\n", stored, kind_name(sn::record().last.kind));
        bad += sn::record().last.kind != error_kind::invalid_operation;
        try
        {
            const auto x {make<f32, std::uint32_t>(0x7f800001U) + make<f32, std::uint32_t>(0x3f800000U)};
            (void)x;
        }
        catch (const std::domain_error& e)
        {
            std::printf("f32 throwing: std::domain_error \"%s\"\n", e.what());
        }
    }
    {
        using H = basic_f64<sn::recording_handler>;
        const auto a {make<H, std::uint64_t>(0x7ff0000000000001ULL)};
        const auto b {make<H, std::uint64_t>(0x3ff0000000000000ULL)};
        sn::reset_record();
        const auto r {a * b};
        (void)r;
        std::printf("f64 handler: kind %s\n", kind_name(sn::record().last.kind));
        bad += sn::record().last.kind != error_kind::invalid_operation;
    }
    std::printf("%s\n", bad ? "MISMATCH: a signaling operand was reported as nan_operation" : "ok");
    return bad ? 1 : 0;
}
