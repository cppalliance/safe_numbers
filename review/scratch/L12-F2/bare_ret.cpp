// Bare check: does returning a float by value quiet a signaling NaN on this target?
#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>

struct box
{
    float v;
    operator float() const noexcept { return v; }
};

__attribute__((noinline)) float ret_float(const float* p) { return *p; }
__attribute__((noinline)) double ret_double(const double* p) { return *p; }
__attribute__((noinline)) void pass_float(float x, std::uint32_t* out) { std::memcpy(out, &x, sizeof(x)); }

int main()
{
    std::printf("FLT_EVAL_METHOD=%d\n", static_cast<int>(FLT_EVAL_METHOD));
    const std::uint32_t snan_bits {0x7f800001U};
    float f {};
    std::memcpy(&f, &snan_bits, sizeof(f));

    float r {ret_float(&f)};
    std::uint32_t rb {};
    std::memcpy(&rb, &r, sizeof(rb));
    std::printf("return float by value : %08x\n", static_cast<unsigned>(rb));

    std::uint32_t pb {};
    pass_float(f, &pb);
    std::printf("pass float by value   : %08x\n", static_cast<unsigned>(pb));

    box b {};
    std::memcpy(&b, &snan_bits, sizeof(snan_bits));
    const float c {static_cast<float>(b)};
    std::uint32_t cb {};
    std::memcpy(&cb, &c, sizeof(cb));
    std::printf("conversion operator   : %08x\n", static_cast<unsigned>(cb));

    const std::uint64_t dsnan_bits {0x7ff0000000000001ULL};
    double d {};
    std::memcpy(&d, &dsnan_bits, sizeof(d));
    double dr {ret_double(&d)};
    std::uint64_t drb {};
    std::memcpy(&drb, &dr, sizeof(drb));
    std::printf("return double by value: %016llx\n", static_cast<unsigned long long>(drb));
    return 0;
}
