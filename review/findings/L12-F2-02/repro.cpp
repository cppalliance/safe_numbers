// L12-F2-02: lane i of a simd::vec<f32, N> operation (+ - *, overflowing_*, == <, min, max) must
// equal the scalar f32 operation on lane i (C.SIMD.RULE.1), also when an operand or the result
// is subnormal.
//
// The reference is the scalar operator of the same element type, called once per lane from a
// function that is not inlined, with operands read through volatile objects, so the compiler
// cannot merge the reference lanes into a vector operation.
// Prints "VIOLATION: ..." and returns 1 when a vector lane differs from the scalar operation.
// With -DSN_BARE_ONLY the program uses no library header: it shows what the compiler does with
// four float additions on a plain struct (prints "BARE: ..." and returns 0).

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {

template <typename T>
[[gnu::noinline]] auto launder_value(const T value) -> T
{
    volatile T slot {value};
    return slot;
}

auto bits_of(const float value) -> std::uint32_t
{
    return std::bit_cast<std::uint32_t>(value);
}

// FLT_MIN (0x00800000), subnormals of both signs, and ordinary values
constexpr std::uint32_t pool[] {
    0x00800000U, 0x807fffffU, 0x00000001U, 0x007fffffU, 0x00000003U, 0x80000001U, 0x00800001U,
    0x3f000000U, 0x3f800000U, 0x40000000U, 0x4d800000U, 0x00ffffffU, 0x3e800000U, 0xbf000000U,
    0x00000000U, 0x80000000U};
constexpr int pool_size {static_cast<int>(sizeof(pool) / sizeof(pool[0]))};
constexpr char op_symbols[] {'+', '-', '*'};

} // namespace

#ifdef SN_BARE_ONLY

namespace {

struct four
{
    std::array<float, 4> lanes;
};

[[gnu::noinline]] auto bare_add(const four& lhs, const four& rhs) -> four
{
    return four {{lhs.lanes[0] + rhs.lanes[0], lhs.lanes[1] + rhs.lanes[1], lhs.lanes[2] + rhs.lanes[2], lhs.lanes[3] + rhs.lanes[3]}};
}

[[gnu::noinline]] auto bare_scalar_add(const float lhs, const float rhs) -> float
{
    return launder_value(lhs) + launder_value(rhs);
}

} // namespace

int main()
{
    const four a {{std::bit_cast<float>(pool[0]), std::bit_cast<float>(pool[2]), 1.0F, 2.0F}};
    const four b {{std::bit_cast<float>(pool[1]), std::bit_cast<float>(pool[2]), 1.0F, 2.0F}};
    const auto r {bare_add(a, b)};
    for (std::size_t i {}; i < 2U; ++i)
    {
        std::printf("BARE: %08x + %08x: four additions on a struct give %08x, one scalar addition gives %08x\n",
                    static_cast<unsigned>(bits_of(a.lanes[i])), static_cast<unsigned>(bits_of(b.lanes[i])),
                    static_cast<unsigned>(bits_of(r.lanes[i])),
                    static_cast<unsigned>(bits_of(bare_scalar_add(a.lanes[i], b.lanes[i]))));
    }
    return 0;
}

#else

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/overflow_policy.hpp>
#include <boost/safe_numbers/simd.hpp>

using namespace boost::safe_numbers;

namespace {

// Returns the fallback: no input of this program reaches it (every exact result is finite)
struct counting
{
    static inline int calls {};

    template <typename B>
    constexpr auto on_error(error_kind, const B fallback, const char*) const noexcept -> B
    {
        if (!std::is_constant_evaluated())
        {
            ++calls;
        }
        return fallback;
    }
};

template <typename E>
[[gnu::noinline]] auto scalar_lane(const int op, const float lhs, const float rhs) -> float
{
    const E x {launder_value(lhs)};
    const E y {launder_value(rhs)};
    switch (op)
    {
        case 0:
            return static_cast<float>(x + y);
        case 1:
            return static_cast<float>(x - y);
        default:
            return static_cast<float>(x * y);
    }
}

template <typename E, int N>
[[gnu::noinline]] auto vector_lanes(const int op, const std::array<float, N>& lhs, const std::array<float, N>& rhs)
    -> std::array<float, N>
{
    const simd::vec<E, N> x {lhs};
    const simd::vec<E, N> y {rhs};
    switch (op)
    {
        case 0:
            return static_cast<std::array<float, N>>(x + y);
        case 1:
            return static_cast<std::array<float, N>>(x - y);
        default:
            return static_cast<std::array<float, N>>(x * y);
    }
}

template <typename E, int N>
[[gnu::noinline]] auto overflowing_lanes(const int op, const std::array<float, N>& lhs, const std::array<float, N>& rhs)
    -> std::array<float, N>
{
    const simd::vec<E, N> x {lhs};
    const simd::vec<E, N> y {rhs};
    switch (op)
    {
        case 0:
            return static_cast<std::array<float, N>>(overflowing_add(x, y).first);
        case 1:
            return static_cast<std::array<float, N>>(overflowing_sub(x, y).first);
        default:
            return static_cast<std::array<float, N>>(overflowing_mul(x, y).first);
    }
}

int g_printed {};

// All lanes of all pool pairs for one element type and lane count; returns the mismatch count
template <typename E, int N>
auto check(const char* const name, const bool use_overflowing) -> int
{
    int mismatches {};
    int lanes {};
    for (int op {}; op < 3; ++op)
    {
        for (int i {}; i < pool_size; ++i)
        {
            for (int j {}; j < pool_size; ++j)
            {
                std::array<float, N> a {};
                std::array<float, N> b {};
                for (int k {}; k < N; ++k)
                {
                    a[static_cast<std::size_t>(k)] = std::bit_cast<float>(pool[(i + k) % pool_size]);
                    b[static_cast<std::size_t>(k)] = std::bit_cast<float>(pool[(j + 2 * k) % pool_size]);
                }
                const auto r {use_overflowing ? overflowing_lanes<E, N>(op, a, b) : vector_lanes<E, N>(op, a, b)};
                for (int k {}; k < N; ++k)
                {
                    const auto lane {static_cast<std::size_t>(k)};
                    const auto want {bits_of(scalar_lane<E>(op, a[lane], b[lane]))};
                    const auto got {bits_of(r[lane])};
                    ++lanes;
                    if (want == got)
                    {
                        continue;
                    }
                    ++mismatches;
                    if (g_printed < 8 && mismatches <= 2)
                    {
                        ++g_printed;
                        std::printf("VIOLATION: %s<%s, %d> lane %d: 0x%08x (%a) %c 0x%08x (%a): the vector lane is 0x%08x (%a), "
                                    "the scalar %s operation gives 0x%08x (%a)\n",
                                    use_overflowing ? "overflowing_* on simd::vec" : "simd::vec", name, N, k,
                                    static_cast<unsigned>(bits_of(a[lane])), static_cast<double>(a[lane]), op_symbols[op],
                                    static_cast<unsigned>(bits_of(b[lane])), static_cast<double>(b[lane]),
                                    static_cast<unsigned>(got), static_cast<double>(r[lane]), name,
                                    static_cast<unsigned>(want), static_cast<double>(std::bit_cast<float>(want)));
                    }
                }
            }
        }
    }
    std::printf("%s<%s, %d>: %d of %d lanes differ from the scalar operation\n",
                use_overflowing ? "overflowing_* on simd::vec" : "simd::vec", name, N, mismatches, lanes);
    return mismatches;
}

// Scalar comparison of one lane: 0 is ==, 1 is <
[[gnu::noinline]] auto scalar_compare(const int op, const float lhs, const float rhs) -> bool
{
    const f32 x {launder_value(lhs)};
    const f32 y {launder_value(rhs)};
    return op == 0 ? x == y : x < y;
}

template <int N>
[[gnu::noinline]] auto vector_compare(const int op, const std::array<float, N>& lhs, const std::array<float, N>& rhs)
    -> std::array<bool, N>
{
    const simd::vec<f32, N> x {lhs};
    const simd::vec<f32, N> y {rhs};
    const auto mask {op == 0 ? x == y : x < y};
    std::array<bool, N> result {};
    for (int k {}; k < N; ++k)
    {
        result[static_cast<std::size_t>(k)] = mask[k];
    }
    return result;
}

// Scalar min or max of one lane: 0 is std::min, 1 is std::max
[[gnu::noinline]] auto scalar_select(const int op, const float lhs, const float rhs) -> float
{
    const f32 x {launder_value(lhs)};
    const f32 y {launder_value(rhs)};
    return static_cast<float>(op == 0 ? std::min(x, y) : std::max(x, y));
}

template <int N>
[[gnu::noinline]] auto vector_select(const int op, const std::array<float, N>& lhs, const std::array<float, N>& rhs)
    -> std::array<float, N>
{
    const simd::vec<f32, N> x {lhs};
    const simd::vec<f32, N> y {rhs};
    return static_cast<std::array<float, N>>(op == 0 ? simd::min(x, y) : simd::max(x, y));
}

// Comparison masks and min / max lanes of all pool pairs; returns the mismatch count
template <int N>
auto check_compare() -> int
{
    constexpr const char* compare_names[] {"==", "<"};
    constexpr const char* select_names[] {"min", "max"};
    int mask_mismatches {};
    int select_mismatches {};
    int lanes {};
    for (int op {}; op < 2; ++op)
    {
        for (int i {}; i < pool_size; ++i)
        {
            for (int j {}; j < pool_size; ++j)
            {
                std::array<float, N> a {};
                std::array<float, N> b {};
                for (int k {}; k < N; ++k)
                {
                    a[static_cast<std::size_t>(k)] = std::bit_cast<float>(pool[(i + k) % pool_size]);
                    b[static_cast<std::size_t>(k)] = std::bit_cast<float>(pool[(j + 3 * k) % pool_size]);
                }
                const auto mask {vector_compare<N>(op, a, b)};
                const auto picked {vector_select<N>(op, a, b)};
                for (int k {}; k < N; ++k)
                {
                    const auto lane {static_cast<std::size_t>(k)};
                    ++lanes;
                    const auto want_mask {scalar_compare(op, a[lane], b[lane])};
                    if (want_mask != mask[lane])
                    {
                        ++mask_mismatches;
                        if (mask_mismatches <= 2)
                        {
                            std::printf("VIOLATION: simd::vec<f32, %d> lane %d: 0x%08x (%a) %s 0x%08x (%a): the mask lane is %s, "
                                        "the scalar f32 comparison is %s\n", N, k,
                                        static_cast<unsigned>(bits_of(a[lane])), static_cast<double>(a[lane]), compare_names[op],
                                        static_cast<unsigned>(bits_of(b[lane])), static_cast<double>(b[lane]),
                                        mask[lane] ? "true" : "false", want_mask ? "true" : "false");
                        }
                    }
                    const auto want_bits {bits_of(scalar_select(op, a[lane], b[lane]))};
                    if (want_bits != bits_of(picked[lane]))
                    {
                        ++select_mismatches;
                        if (select_mismatches <= 2)
                        {
                            std::printf("VIOLATION: simd::%s on simd::vec<f32, %d> lane %d of 0x%08x (%a) and 0x%08x (%a): the vector "
                                        "lane is 0x%08x, std::%s of the scalar f32 values is 0x%08x\n", select_names[op], N, k,
                                        static_cast<unsigned>(bits_of(a[lane])), static_cast<double>(a[lane]),
                                        static_cast<unsigned>(bits_of(b[lane])), static_cast<double>(b[lane]),
                                        static_cast<unsigned>(bits_of(picked[lane])), select_names[op], static_cast<unsigned>(want_bits));
                        }
                    }
                }
            }
        }
    }
    std::printf("simd::vec<f32, %d> == and <: %d of %d mask lanes differ from the scalar comparison; min and max: %d of %d lanes differ\n",
                N, mask_mismatches, lanes, select_mismatches, lanes);
    return mask_mismatches + select_mismatches;
}

} // namespace

int main()
{
    int mismatches {};
    mismatches += check<f32, 4>("f32", false);
    mismatches += check<f32, 8>("f32", false);
    mismatches += check<f32, 16>("f32", false);
    mismatches += check<f32, 3>("f32", false);
    mismatches += check<sat_f32, 4>("sat_f32", false);
    mismatches += check<basic_f32<counting>, 4>("basic_f32<H>", false);
    mismatches += check<f32, 4>("f32", true);
    mismatches += check_compare<4>();
    mismatches += check_compare<16>();

    if (counting::calls != 0)
    {
        std::printf("note: the handler was called %d time(s)\n", counting::calls);
    }

    if (mismatches != 0)
    {
        std::printf("VIOLATION: %d vector or mask lanes differ from the scalar operation on the same operands\n", mismatches);
        return 1;
    }

    std::printf("ok: every vector lane equals the scalar operation\n");
    return 0;
}

#endif
