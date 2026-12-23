// GCC 16.2.0 (x86-64 and arm64) gives a wrong answer at -O2 and -O3. Right at -O0 and -O1, with
// -fno-tree-vrp, on GCC 11.5, 12.5, 13.3, 14.4 and 15.3, and on Clang. No undefined behavior (UBSan).
// Found while writing detail/compile_assert_operands.hpp, which does not use this form.
//   g++ -std=c++20 -O2 gcc16_vrp_miscompile.cpp && ./a.out     expected "wrong 0", GCC 16.2 prints "wrong 4"
#include <cstdint>
#include <cstdio>

using u64 = std::uint64_t;

struct magnitude { u64 high; u64 low; bool negative; };

[[gnu::always_inline]] inline magnitude split(short a)
{
    bool n = a < 0;
    u64 h = n ? ~u64(0) : 0, l = static_cast<u64>(a);
    return n ? magnitude{~h + u64(l == 0), ~l + 1, true} : magnitude{h, l, false};
}

[[gnu::always_inline]] inline u64 high_word(u64 a, u64 b)
{
    const u64 m = 0xffffffffu;
    u64 middle = (a >> 32) * (b & m) + (((a & m) * (b & m)) >> 32);
    u64 cross = (a & m) * (b >> 32) + (middle & m);
    return (a >> 32) * (b >> 32) + (middle >> 32) + (cross >> 32);
}

// Whether a * b fits in 16 bits
[[gnu::always_inline]] inline bool fits(short a, short b)
{
    magnitude x = split(a), y = split(b);
    u64 s = x.high ? y.low : x.low, d = x.high | y.high, c = high_word(x.low, y.low);
    bool two = (x.high == 0 || y.high == 0) && high_word(d, s) == 0 && d * s <= ~u64(0) - c;
    u64 h = d * s + c, l = x.low * y.low;
    return two && ((h == 0 && l <= 32767) || (x.negative != y.negative && h == 0 && l == 32768));
}

[[gnu::noipa]] int wrong(const short* p, int n)
{
    int count = 0;
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            int r = int(p[i]) * p[j];
            count += fits(p[i], p[j]) != (r >= -32768 && r <= 32767);
        }
    }
    return count;
}

int main()
{
    short v[] = {1, -32768, 2, -16384, 5, -1, 32767, 0, -3, 100};
    std::printf("wrong %d\n", wrong(v, 10));
}
