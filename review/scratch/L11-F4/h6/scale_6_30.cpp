#include <boost/safe_numbers.hpp>
#include <cstdint>
using namespace boost::safe_numbers;
u32 work0(u32 a, u32 b, u32 c, i32 x, i32 y)
{
    u32 acc {a};
    i32 s {x};
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    return s > i32{0} ? acc : a;
}
u32 work1(u32 a, u32 b, u32 c, i32 x, i32 y)
{
    u32 acc {a};
    i32 s {x};
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    return s > i32{0} ? acc : a;
}
u32 work2(u32 a, u32 b, u32 c, i32 x, i32 y)
{
    u32 acc {a};
    i32 s {x};
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    return s > i32{0} ? acc : a;
}
u32 work3(u32 a, u32 b, u32 c, i32 x, i32 y)
{
    u32 acc {a};
    i32 s {x};
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    return s > i32{0} ? acc : a;
}
u32 work4(u32 a, u32 b, u32 c, i32 x, i32 y)
{
    u32 acc {a};
    i32 s {x};
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    return s > i32{0} ? acc : a;
}
u32 work5(u32 a, u32 b, u32 c, i32 x, i32 y)
{
    u32 acc {a};
    i32 s {x};
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    acc = acc + b;
    acc = acc / c;
    acc = acc * b;
    acc = acc - a;
    s = s + y;
    s = s / y;
    return s > i32{0} ? acc : a;
}
#if SN_BAD == 1
u32 bad() { return u32{10} / u32{0}; }
#elif SN_BAD == 2
u32 bad() { return u32{4000000000} + u32{4000000000}; }
#elif SN_BAD == 3
u32 bad() { return u32{1} << u32{40}; }
#elif SN_BAD == 4
i32 bad() { return i32{INT32_MIN} / i32{-1}; }
#elif SN_BAD == 5
i32 bad() { return i32{10} / i32{0}; }
#endif
int main() { return 0; }
