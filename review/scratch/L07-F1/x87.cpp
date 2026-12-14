// x87 probe (i386, -mfpmath=387): a sum just beyond max that rounds to max when stored.
// Does any form reach BOOST_SAFE_NUMBERS_UNREACHABLE (trap with -fsanitize=unreachable), or
// deliver a non-finite value with no error?
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <bit>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;

struct kind_handler
{
    template <class B>
    static constexpr auto on_error(error_kind k, B fallback, const char*) noexcept -> B
    {
        last = static_cast<int>(k);
        return fallback;
    }
    static inline int last {-1};
};

template <class T>
[[gnu::noinline]] T opaque(T v)
{
    asm volatile("" : : "r"(&v) : "memory");
    return v;
}

template <class F, class Op>
void run(const char* name, const F a, const F b, Op op)
{
    using T = detail::float_basis<F>;
    using H = detail::float_basis<F, kind_handler {}>;
    using S = detail::float_basis<F, overflow_policy::saturate>;
    std::printf("%s: a=%a b=%a\n", name, static_cast<double>(a), static_cast<double>(b));
    try
    {
        const T r {op(T {opaque(a)}, T {opaque(b)})};
        volatile F stored {static_cast<F>(r)};
        std::printf("  throwing: returned %a (%s)\n", static_cast<double>(stored), std::isfinite(stored) ? "finite" : "NOT FINITE, no error");
    }
    catch (const std::exception& e) { std::printf("  throwing: threw \"%s\"\n", e.what()); }
    kind_handler::last = -1;
    {
        const H r {op(H {opaque(a)}, H {opaque(b)})};
        volatile F stored {static_cast<F>(r)};
        std::printf("  handler: kind %d, returned %a (%s)\n", kind_handler::last, static_cast<double>(stored),
                    std::isfinite(stored) ? "finite" : (kind_handler::last < 0 ? "NOT FINITE, handler not called" : "not finite, handler called"));
    }
    {
        const auto p {op(S {opaque(a)}, S {opaque(b)})};
        volatile F stored {static_cast<F>(p)};
        const auto [v, flag] {overflowing_sub(T {opaque(a)}, T {opaque(b)})};
        volatile F ov {static_cast<F>(v)};
        std::printf("  sat: %a; overflowing_sub value %a flag %d%s\n", static_cast<double>(stored), static_cast<double>(ov), flag,
                    (!std::isfinite(ov) && !flag) ? "  NOT FINITE WITH FLAG FALSE" : "");
    }
}

int main()
{
    std::printf("FLT_EVAL_METHOD=%d\n", static_cast<int>(FLT_EVAL_METHOD));
    const auto sub {[](auto x, auto y) { return x - y; }};
    // the pair the random driver stopped on, and neighbours on both sides of the rounding midpoint
    run<float>("f32", std::bit_cast<float>(0xff7fffffU), std::bit_cast<float>(0x6afd2cf9U), sub);
    run<float>("f32 just below the midpoint", -FLT_MAX, 0x1.fffffep+102F, sub);
    run<float>("f32 at the midpoint", -FLT_MAX, 0x1p+103F, sub);
    run<float>("f32 above the midpoint", -FLT_MAX, 0x1.000002p+103F, sub);
    run<double>("f64 below the midpoint", -DBL_MAX, 0x1p+969, sub);
    run<double>("f64 just below the midpoint", -DBL_MAX, 0x1.fffffffffffffp+969, sub);
    run<double>("f64 at the midpoint", -DBL_MAX, 0x1p+970, sub);
    {
        using B = bounded_float<-FLT_MAX, FLT_MAX>;
        try
        {
            const B r {B {f32 {opaque(-FLT_MAX)}} - B {f32 {opaque(0x1p+100F)}}};
            volatile float stored {static_cast<float>(r)};
            std::printf("bounded_float<-max,max>: returned %a\n", static_cast<double>(stored));
        }
        catch (const std::exception& e) { std::printf("bounded_float<-max,max>: threw \"%s\"\n", e.what()); }
    }
    return 0;
}
