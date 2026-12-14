#include <compare>
#include <cstdio>
#include <limits>

template <class T>
[[gnu::noinline]] T opaque(T v)
{
    asm volatile("" : : "r"(&v) : "memory");
    return v;
}

[[gnu::noinline]] int f(const float a, const float b)
{
    int r {0};
    r |= (a == b) ? 1 : 0;
    r |= (a != b) ? 2 : 0;
    r |= (a < b) ? 4 : 0;
    r |= (a <= b) ? 8 : 0;
    r |= (a > b) ? 16 : 0;
    r |= (a >= b) ? 32 : 0;
    const auto o {a <=> b};
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;
    return r;
}

[[gnu::noinline]] int g(const float a, const float b)
{
    int r {0};
    const auto o {a <=> b};
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;
    return r;
}

int main()
{
    const float nan {std::numeric_limits<float>::quiet_NaN()};
    const float v[] {1.0f, 2.0f, nan};
    for (const float x : v)
    {
        for (const float y : v)
        {
            std::printf("f(%g, %g) = 0x%03x  g = 0x%03x\n", x, y, f(opaque(x), opaque(y)), g(opaque(x), opaque(y)));
        }
    }
    std::printf("sizeof(partial_ordering)=%zu unordered byte=%d\n", sizeof(std::partial_ordering), (int)__builtin_bit_cast(signed char, std::partial_ordering::unordered));
}
