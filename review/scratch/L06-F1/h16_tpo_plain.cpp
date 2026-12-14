// H16 control: is a template parameter object of an over-aligned structural type placed at an aligned address?
// No library code. Under UBSan a misaligned placement is reported as "load of misaligned address".
#include <cstdint>
#include <cstdio>
struct alignas(16) S
{
    std::uint64_t lo;
    std::uint64_t hi;
};
struct T
{
    std::uint64_t x;
};
template <auto V>
[[gnu::noinline]] const void* addr_s() { const S& r {V}; return &r; }
template <auto V>
[[gnu::noinline]] const void* addr_t() { const T& r {V}; return &r; }
template <auto V>
[[gnu::noinline]] std::uint64_t load(const S v = V) { return v.hi; }
int main()
{
    const void* p[] {addr_t<T {1}>(), addr_s<S {1, 2}>(), addr_t<T {2}>(), addr_s<S {3, 4}>(), addr_t<T {3}>(), addr_s<S {5, 6}>()};
    int misaligned {};
    for (int i {1}; i < 6; i += 2)
    {
        const bool bad {(reinterpret_cast<std::uintptr_t>(p[i]) % alignof(S)) != 0};
        std::printf("S object at %p%s\n", p[i], bad ? "  <- not 16-byte aligned" : "");
        misaligned += bad ? 1 : 0;
    }
    std::printf("%llu\n", static_cast<unsigned long long>(load<S {1, 2}>() + load<S {3, 4}>() + load<S {5, 6}>()));
    std::printf("misaligned=%d\n", misaligned);
    return 0;
}
