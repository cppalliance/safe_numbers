// Probe: signaling NaN lane of simd::vec<f32 / f64> on a target that returns floats in st(0).
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <array>
#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

static int g_calls {};
static error_kind g_kind {};

struct handler
{
    template <typename B>
    constexpr auto on_error(const error_kind k, const B fallback, const char*) const noexcept -> B
    {
        if (!std::is_constant_evaluated())
        {
            ++g_calls;
            g_kind = k;
        }
        return fallback;
    }
};

template <typename T, typename H, typename B, typename Bits, int N>
static int run(const char* name, const Bits snan, const Bits one)
{
    int bad {};
    for (int op {}; op < 4; ++op)
    {
        for (int lane {}; lane < N; ++lane)
        {
            std::array<B, N> la {};
            std::array<B, N> lb {};
            for (int i {}; i < N; ++i)
            {
                std::memcpy(&la[static_cast<std::size_t>(i)], i == lane ? &snan : &one, sizeof(B));
                std::memcpy(&lb[static_cast<std::size_t>(i)], &one, sizeof(B));
            }
            const simd::vec<H, N> ha {la};
            const simd::vec<H, N> hb {lb};
            g_calls = 0;
            switch (op)
            {
                case 0: static_cast<void>(ha + hb); break;
                case 1: static_cast<void>(hb - ha); break;
                case 2: static_cast<void>(ha * hb); break;
                default: static_cast<void>(hb / ha); break;
            }
            const bool hok {g_calls == 1 && g_kind == error_kind::invalid_operation};
            const simd::vec<T, N> ta {la};
            const simd::vec<T, N> tb {lb};
            std::string what {"none"};
            try
            {
                switch (op)
                {
                    case 0: static_cast<void>(ta + tb); break;
                    case 1: static_cast<void>(tb - ta); break;
                    case 2: static_cast<void>(ta * tb); break;
                    default: static_cast<void>(tb / ta); break;
                }
            }
            catch (const std::domain_error& e)
            {
                what = e.what();
            }
            const bool tok {what.rfind("Invalid operation", 0) == 0};
            if (!hok || !tok)
            {
                ++bad;
                if (bad <= 2)
                {
                    std::printf("MISMATCH: vec<%s,%d> op %c lane %d: handler calls=%d kind=%d; what=\"%s\"\n", name, N, "+-*/"[op], lane, g_calls, static_cast<int>(g_kind), what.c_str());
                }
            }
        }
    }
    return bad;
}

int main()
{
    std::printf("FLT_EVAL_METHOD=%d\n", static_cast<int>(FLT_EVAL_METHOD));
    int bad {};
    bad += run<f32, basic_f32<handler>, float, std::uint32_t, 4>("f32", 0x7f800001U, 0x3f800000U);
    bad += run<f32, basic_f32<handler>, float, std::uint32_t, 3>("f32", 0xffa00000U, 0x3f800000U);
    bad += run<f64, basic_f64<handler>, double, std::uint64_t, 2>("f64", 0x7ff0000000000001ULL, 0x3ff0000000000000ULL);
    bad += run<f64, basic_f64<handler>, double, std::uint64_t, 5>("f64", 0xfff4000000000000ULL, 0x3ff0000000000000ULL);
    std::printf("%s (%d)\n", bad == 0 ? "ok" : "bad", bad);
    return bad == 0 ? 0 : 1;
}
