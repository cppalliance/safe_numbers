// Runtime operands only. Three hot loops; prints a checksum and the seconds each loop took.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <chrono>
#include <cstdio>
#include <vector>

using namespace boost::safe_numbers;

[[gnu::noinline]] u32 reduce(u32 a, u32 b)
{
    const u32 num {a};
    while (b != u32 {0U})
    {
        const u32 t {a % b};
        a = b;
        b = t;
    }
    return num / a;
}

[[gnu::noinline]] u64 quotients(const std::vector<u32>& n, const std::vector<u32>& d)
{
    u64 acc {0U};
    for (std::size_t i {0}; i < n.size(); ++i)
    {
        acc += u64 {std::uint64_t {static_cast<std::uint32_t>(n[i] / d[i])}};
    }
    return acc;
}

[[gnu::noinline]] i64 poly(const std::vector<i32>& x)
{
    i64 acc {0};
    for (const auto v : x)
    {
        const i32 t {(v * i32 {3} + i32 {7}) / i32 {5} - v % i32 {11}};
        acc += i64 {std::int64_t {static_cast<std::int32_t>(t)}};
    }
    return acc;
}

template <class F>
double seconds(F&& f)
{
    const auto t0 {std::chrono::steady_clock::now()};
    f();
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

int main()
{
    const std::size_t n {sn::opaque(std::size_t {1} << 20)};
    std::vector<u32> num;
    std::vector<u32> den;
    std::vector<i32> xs;
    std::uint32_t s {12345U};
    for (std::size_t i {0}; i < n; ++i)
    {
        s = s * 1664525U + 1013904223U;
        num.emplace_back(s);
        den.emplace_back((s >> 20) + 1U);
        xs.emplace_back(static_cast<std::int32_t>(s >> 12));
    }
    u64 c1 {0U};
    u64 c2 {0U};
    i64 c3 {0};
    const double t1 {seconds([&] { for (int r {0}; r < 8; ++r) { for (std::size_t i {0}; i < n; ++i) { c1 += u64 {std::uint64_t {static_cast<std::uint32_t>(reduce(num[i], den[i]))}}; } } })};
    const double t2 {seconds([&] { for (int r {0}; r < 200; ++r) { c2 += quotients(num, den); } })};
    const double t3 {seconds([&] { for (int r {0}; r < 200; ++r) { c3 += poly(xs); } })};
    std::printf("checksum %llu %llu %lld  gcd %.3f  quotients %.3f  poly %.3f\n",
                static_cast<unsigned long long>(static_cast<std::uint64_t>(c1)), static_cast<unsigned long long>(static_cast<std::uint64_t>(c2)),
                static_cast<long long>(static_cast<std::int64_t>(c3)), t1, t2, t3);
    return 0;
}
