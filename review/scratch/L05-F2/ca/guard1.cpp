// Valid code: an operation that would fail is guarded by a comparison of the same constant operands.
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

template <typename V> [[gnu::noinline]] void sink(const V&) {}

#ifdef CASE_A
// library function with valid constant operands
void f() { sink(abs_diff(u32 {0U}, u32 {5U})); }
#endif
#ifdef CASE_B
// guarded division, constant zero divisor never used
void f()
{
    const u32 total {100U};
    const u32 count {0U};
    u32 mean {0U};
    if (count != u32 {0U})
    {
        mean = total / count;
    }
    sink(mean);
}
#endif
#ifdef CASE_C
// user-written absolute difference
void f()
{
    const u32 a {0U};
    const u32 b {5U};
    sink(a > b ? a - b : b - a);
}
#endif
#ifdef CASE_D
// signed: guarded MIN / -1
void f()
{
    const i32 a {INT32_MIN};
    const i32 b {-1};
    i32 q {INT32_MAX};
    if (!(a == i32 {INT32_MIN} && b == i32 {-1}))
    {
        q = a / b;
    }
    sink(q);
}
#endif
#ifdef CASE_E
// guarded shift
void f()
{
    const u32 s {40U};
    u32 r {0U};
    if (s < u32 {31U})
    {
        r = u32 {1U} << s;
    }
    sink(r);
}
#endif
#ifdef CASE_F
// guarded signed division by zero
void f()
{
    const i32 total {100};
    const i32 count {0};
    i32 mean {0};
    if (count != i32 {0})
    {
        mean = total / count;
    }
    sink(mean);
}
#endif
#ifdef CASE_G
// guarded increment-like addition at the maximum
void f()
{
    const u8 level {255};
    u8 next {level};
    if (level < u8 {255})
    {
        next = level + u8 {1};
    }
    sink(next);
}
#endif

int main()
{
    f();
    std::puts("ok");
    return 0;
}
