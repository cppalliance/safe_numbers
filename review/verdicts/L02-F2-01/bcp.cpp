// Standalone probe, no library: what __builtin_constant_p yields in an inlined callee for
// (1) a class object, (2) a call to a constexpr comparison operator on it, (3) a plain integer,
// (4) a plain bool computed from the class object before the guard.
#include <cstdio>

struct wide
{
    unsigned long long low;
    unsigned long long high;
};

constexpr bool operator!=(const wide lhs, const unsigned rhs) noexcept
{
    return lhs.high != 0U || lhs.low != rhs;
}

inline __attribute__((always_inline)) int probe_wide(const wide d)
{
    const bool nonzero {d != 0U};
    return (__builtin_constant_p(d) ? 1 : 0) | (__builtin_constant_p(d != 0U) ? 2 : 0) | (__builtin_constant_p(nonzero) ? 8 : 0);
}

inline __attribute__((always_inline)) int probe_int(const unsigned long long d)
{
    return (__builtin_constant_p(d) ? 4 : 0) | (__builtin_constant_p(d != 0U) ? 16 : 0);
}

int main()
{
    // bit 0: class object, bit 1: operator call, bit 3: bool local; bit 2: integer, bit 4: integer compare
    std::printf("wide=%d int=%d\n", probe_wide(wide {0U, 0U}), probe_int(0U));
    return 0;
}
