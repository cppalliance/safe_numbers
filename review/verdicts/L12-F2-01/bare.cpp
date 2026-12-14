// L12-F2-01 validator probe, no library header: does a float or double returned by value from a
// function that is not inlined keep a signaling NaN pattern on this target?
// Also mirrors the library's shape: a struct with a by-value conversion operator.

#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>

struct wrap32
{
    float v;
    [[gnu::noinline]] explicit operator float() const noexcept { return v; }
};

struct wrap64
{
    double v;
    [[gnu::noinline]] explicit operator double() const noexcept { return v; }
};

[[gnu::noinline]] auto by_value_arg(const float x) -> std::uint32_t
{
    std::uint32_t bits {};
    std::memcpy(&bits, &x, sizeof(bits));
    return bits;
}

int main()
{
    const std::uint32_t s32 {0x7f800001U};
    const std::uint64_t s64 {0x7ff0000000000001ULL};
    wrap32 a {};
    wrap64 b {};
    std::memcpy(&a.v, &s32, sizeof(s32));
    std::memcpy(&b.v, &s64, sizeof(s64));

    const float fa {static_cast<float>(a)};
    const double fb {static_cast<double>(b)};
    std::uint32_t ra {};
    std::uint64_t rb {};
    std::memcpy(&ra, &fa, sizeof(ra));
    std::memcpy(&rb, &fb, sizeof(rb));

    std::printf("pointer bits %d, FLT_EVAL_METHOD %d", static_cast<int>(sizeof(void*) * 8), static_cast<int>(FLT_EVAL_METHOD));
#ifdef __SSE2_MATH__
    std::printf(", __SSE2_MATH__");
#endif
#ifdef __i386__
    std::printf(", __i386__");
#endif
    std::printf("\n");
    std::printf("float  0x7f800001 returned by value: 0x%08x\n", static_cast<unsigned>(ra));
    std::printf("double 0x7ff0000000000001 returned by value: 0x%016llx\n", static_cast<unsigned long long>(rb));
    std::printf("float  0x7f800001 passed by value:   0x%08x\n", static_cast<unsigned>(by_value_arg(a.v)));
    return 0;
}
