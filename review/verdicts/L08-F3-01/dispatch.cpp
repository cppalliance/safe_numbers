// L08-F3-01, validator probe: the shape of a runtime ISA dispatch.
//
// One kernel source built twice (-DPART=1 baseline, -DPART=2 with -mavx2) and linked.
// The kernels take and return only pointers and builtin values, so no simd::vec appears
// in any user signature. main calls both kernels on the same data, as a dispatcher would
// call one of them, and compares with builtin arithmetic.
// Returns 0 when both kernels give the documented results, 1 otherwise.

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

#ifndef PART
#  error "build with -DPART=1 and -DPART=2"
#endif

using namespace boost::safe_numbers;

// The wrapping handler of policies.adoc: the fallback (the wrapped value) becomes the lane
struct wrapping
{
    template <typename B>
    constexpr auto on_error(error_kind, const B fallback, const char*) const noexcept -> B
    {
        return fallback;
    }
};

using w32 = basic_u32<wrapping>;

#if PART == 1
#  define NAME(x) x##_p1
#else
#  define NAME(x) x##_p2
#endif

// out[i] = a[i] + b[i] + a[i] for n lanes in blocks of 8, checked.
// Returns 0, or 1 when a lane overflowed (std::overflow_error), or 2 on another exception.
int NAME(checked_kernel)(const std::uint32_t* a, const std::uint32_t* b, std::uint32_t* out, const std::size_t n)
{
    try
    {
        for (std::size_t i {}; i + 8U <= n; i += 8U)
        {
            std::array<std::uint32_t, 8> la {};
            std::array<std::uint32_t, 8> lb {};
            for (std::size_t k {}; k < 8U; ++k)
            {
                la[k] = a[i + k];
                lb[k] = b[i + k];
            }

            const simd::vec<u32, 8> va {la};
            const simd::vec<u32, 8> vb {lb};
            const auto s {va + vb};
            const auto t {s + va};
            const auto res {static_cast<std::array<std::uint32_t, 8>>(t)};
            for (std::size_t k {}; k < 8U; ++k)
            {
                out[i + k] = res[k];
            }
        }

        return 0;
    }
    catch (const std::overflow_error&)
    {
        return 1;
    }
    catch (...)
    {
        return 2;
    }
}

// The same sum on a handler type whose failing lanes wrap: never throws
int NAME(wrapping_kernel)(const std::uint32_t* a, const std::uint32_t* b, std::uint32_t* out, const std::size_t n)
{
    try
    {
        for (std::size_t i {}; i + 8U <= n; i += 8U)
        {
            std::array<std::uint32_t, 8> la {};
            std::array<std::uint32_t, 8> lb {};
            for (std::size_t k {}; k < 8U; ++k)
            {
                la[k] = a[i + k];
                lb[k] = b[i + k];
            }

            const simd::vec<w32, 8> va {la};
            const simd::vec<w32, 8> vb {lb};
            const auto s {va + vb};
            const auto t {s + va};
            const auto res {static_cast<std::array<std::uint32_t, 8>>(t)};
            for (std::size_t k {}; k < 8U; ++k)
            {
                out[i + k] = res[k];
            }
        }

        return 0;
    }
    catch (...)
    {
        return 2;
    }
}

#if PART == 2

int checked_kernel_p1(const std::uint32_t*, const std::uint32_t*, std::uint32_t*, std::size_t);
int wrapping_kernel_p1(const std::uint32_t*, const std::uint32_t*, std::uint32_t*, std::size_t);

using kernel = int (*)(const std::uint32_t*, const std::uint32_t*, std::uint32_t*, std::size_t);

static int g_bad {};

// Runs one kernel and compares the status and every output lane with builtin arithmetic
static void check(const char* what, const kernel k, const std::uint32_t* a, const std::uint32_t* b,
                  const int want_status, const bool compare_lanes)
{
    constexpr std::size_t n {16U};
    alignas(64) std::uint32_t out[n] {};
    const int status {k(a, b, out, n)};
    bool ok {status == want_status};
    std::size_t first_bad {n};
    if (compare_lanes)
    {
        for (std::size_t i {}; i < n; ++i)
        {
            const std::uint32_t want {a[i] + b[i] + a[i]};
            if (out[i] != want && first_bad == n)
            {
                first_bad = i;
                ok = false;
            }
        }
    }

    if (!ok)
    {
        ++g_bad;
        std::printf("VIOLATION: %s: status %d (expected %d)", what, status, want_status);
        if (first_bad != n)
        {
            std::printf(", lane %u is %u (expected %u)", static_cast<unsigned>(first_bad),
                        static_cast<unsigned>(out[first_bad]),
                        static_cast<unsigned>(a[first_bad] + b[first_bad] + a[first_bad]));
        }

        std::printf("\n");
    }

    std::fflush(stdout);
}

int main()
{
    volatile std::uint32_t seed {10U};
    alignas(64) std::uint32_t a[16] {};
    alignas(64) std::uint32_t b[16] {};
    alignas(64) std::uint32_t c[16] {};
    for (std::uint32_t i {}; i < 16U; ++i)
    {
        a[i] = seed + i;
        b[i] = 2U * i;
        c[i] = 2U * i;
    }

    // Lane 13 of c makes a[13] + c[13] exceed max: 23 + (max - 5)
    c[13] = 0xFFFFFFFAU;

    check("baseline kernel, no failing lane", checked_kernel_p1, a, b, 0, true);
    check("avx2 kernel, no failing lane", checked_kernel_p2, a, b, 0, true);
    check("baseline kernel, lane 13 overflows, must report overflow_error", checked_kernel_p1, a, c, 1, false);
    check("avx2 kernel, lane 13 overflows, must report overflow_error", checked_kernel_p2, a, c, 1, false);
    check("baseline kernel, wrapping handler, lane 13 wraps", wrapping_kernel_p1, a, c, 0, true);
    check("avx2 kernel, wrapping handler, lane 13 wraps", wrapping_kernel_p2, a, c, 0, true);

    if (g_bad == 0)
    {
        std::puts("ok");
    }

    return g_bad != 0 ? 1 : 0;
}

#endif
