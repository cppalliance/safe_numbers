// Validator probe: no library, no harness. Plain float select against a constant.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

[[gnu::noinline]] float min_zero(float x) { return std::min(0.0F, x); }          // (x < 0) ? x : 0
[[gnu::noinline]] float tern_lt(float x) { return x < 0.0F ? x : 0.0F; }
[[gnu::noinline]] float max_negzero(float x) { return std::max(-0.0F, x); }      // (-0 < x) ? x : -0
[[gnu::noinline]] float min_one(float x) { return std::min(1.0F, x); }
[[gnu::noinline]] float tern_gt(float x) { return x > 0.0F ? x : 0.0F; }
[[gnu::noinline]] float min_two(float a, float b) { return std::min(a, b); }

static std::uint32_t bits(float f) { std::uint32_t u; std::memcpy(&u, &f, 4); return u; }
static float from(std::uint32_t u) { float f; std::memcpy(&f, &u, 4); return f; }

int main()
{
    volatile std::uint32_t nz {0x80000000U};
    volatile std::uint32_t pz {0x00000000U};
    volatile std::uint32_t sn {0x7FA00000U};
    int rc {0};
    auto chk = [&](const char* what, float got, std::uint32_t want)
    {
        const bool ok {bits(got) == want};
        std::printf("%-28s got %08x want %08x %s\n", what, bits(got), want, ok ? "ok" : "MISMATCH");
        if (!ok) { rc = 1; }
    };
    chk("std::min(0.0f, -0.0f)", min_zero(from(nz)), 0x00000000U);
    chk("-0.0f < 0.0f ? x : 0.0f", tern_lt(from(nz)), 0x00000000U);
    chk("std::max(-0.0f, +0.0f)", max_negzero(from(pz)), 0x80000000U);
    chk("std::min(1.0f, sNaN)", min_one(from(sn)), 0x3F800000U);
    chk("sNaN > 0.0f ? x : 0.0f", tern_gt(from(sn)), 0x00000000U);
    chk("std::min(+0.0f, -0.0f) rt", min_two(from(pz), from(nz)), 0x00000000U);
    return rc;
}
