// Guard page test: loads and stores must not touch memory outside [first, first + min(size, N)).
// The range ends exactly at a PROT_NONE page (and, in a second pass, starts right after one).
// A speculative or vectorized access beyond the range faults: the handler prints VIOLATION.

#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"

#include <sys/mman.h>
#include <unistd.h>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <span>
#include <array>

using namespace boost::safe_numbers;

static const char* volatile g_what {"?"};
static volatile int g_n {};
static volatile int g_k {};

static void on_fault(int)
{
    char buf[256];
    const auto len {std::snprintf(buf, sizeof(buf), "VIOLATION: fault in %s N=%d k=%d\n", g_what, static_cast<int>(g_n), static_cast<int>(g_k))};
    write(1, buf, static_cast<std::size_t>(len));
    _exit(1);
}

template <typename T>
auto mk(const int i) -> T
{
    using B = typename T::basis_type;
    return T{static_cast<B>(i + 1)};
}

template <typename T, int N>
[[gnu::noinline]] auto pl_span(const T* p, std::size_t k) { return simd::partial_load<simd::vec<T, N>>(std::span<const T>{p, k}); }

template <typename T, int N>
[[gnu::noinline]] auto pl_iter(const T* p, std::ptrdiff_t k) { return simd::partial_load<simd::vec<T, N>>(p, k); }

template <typename T, int N>
[[gnu::noinline]] void ps_span(const simd::vec<T, N>& v, T* p, std::size_t k) { simd::partial_store(v, std::span<T>{p, k}); }

template <typename T, int N>
[[gnu::noinline]] void ps_iter(const simd::vec<T, N>& v, T* p, std::ptrdiff_t k) { simd::partial_store(v, p, k); }

template <typename T, int N>
[[gnu::noinline]] auto ul_span(const T* p, std::size_t k) { return simd::unchecked_load<simd::vec<T, N>>(std::span<const T>{p, k}); }

template <typename T, int N>
[[gnu::noinline]] auto ul_iter(const T* p, std::ptrdiff_t k) { return simd::unchecked_load<simd::vec<T, N>>(p, k); }

template <typename T, int N>
[[gnu::noinline]] void us_span(const simd::vec<T, N>& v, T* p, std::size_t k) { simd::unchecked_store(v, std::span<T>{p, k}); }

template <typename T, int N>
[[gnu::noinline]] void us_iter(const simd::vec<T, N>& v, T* p, std::ptrdiff_t k) { simd::unchecked_store(v, p, k); }

static long g_checks {};
static int g_bad {};

template <typename T, int N>
void run(const char* name)
{
    using V = simd::vec<T, N>;
    using B = typename T::basis_type;

    const auto page {static_cast<std::size_t>(sysconf(_SC_PAGESIZE))};
    // layout: [guard][data page(s)][guard]
    const std::size_t data_pages {(sizeof(T) * static_cast<std::size_t>(N + 4)) / page + 1U};
    auto* base {static_cast<unsigned char*>(mmap(nullptr, (data_pages + 2U) * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0))};
    if (base == MAP_FAILED) { std::perror("mmap"); std::exit(2); }
    mprotect(base, page, PROT_NONE);
    mprotect(base + (data_pages + 1U) * page, page, PROT_NONE);

    auto* const lo {reinterpret_cast<T*>(base + page)};
    auto* const hi {reinterpret_cast<T*>(base + (data_pages + 1U) * page)};

    g_n = N;

    const V src {[](const auto i) { return mk<T>(100 + static_cast<int>(i)); }};

    for (int k {}; k <= N + 3; ++k)
    {
        g_k = k;
        const int kk {sn::opaque(k)};

        // Range ends at the guard page: [hi - k, hi)
        T* const first {hi - kk};
        for (int i {}; i < kk; ++i) { first[i] = mk<T>(i); }

        g_what = "partial_load(span) at end";
        const auto a {pl_span<T, N>(first, static_cast<std::size_t>(kk))};
        g_what = "partial_load(it, n) at end";
        const auto b {pl_iter<T, N>(first, kk)};
        for (int i {}; i < N; ++i)
        {
            const auto want {i < kk ? static_cast<B>(mk<T>(i)) : B{}};
            if (static_cast<B>(a[i]) != want || static_cast<B>(b[i]) != want)
            {
                std::printf("VIOLATION: %s N=%d k=%d partial_load lane %d\n", name, N, kk, i);
                ++g_bad;
            }
            ++g_checks;
        }

        g_what = "partial_store(span) at end";
        ps_span<T, N>(src, first, static_cast<std::size_t>(kk));
        for (int i {}; i < kk; ++i)
        {
            const auto want {i < N ? static_cast<B>(src[i]) : static_cast<B>(mk<T>(i))};
            if (static_cast<B>(first[i]) != want) { std::printf("VIOLATION: %s N=%d k=%d partial_store(span) elem %d\n", name, N, kk, i); ++g_bad; }
            ++g_checks;
        }
        for (int i {}; i < kk; ++i) { first[i] = mk<T>(i); }
        g_what = "partial_store(it, n) at end";
        ps_iter<T, N>(src, first, kk);
        for (int i {}; i < kk; ++i)
        {
            const auto want {i < N ? static_cast<B>(src[i]) : static_cast<B>(mk<T>(i))};
            if (static_cast<B>(first[i]) != want) { std::printf("VIOLATION: %s N=%d k=%d partial_store(it) elem %d\n", name, N, kk, i); ++g_bad; }
            ++g_checks;
        }

        if (kk == N)
        {
            // Exactly N elements, ending at the guard page
            for (int i {}; i < kk; ++i) { first[i] = mk<T>(i); }
            g_what = "unchecked_load(span) at end";
            const auto c {ul_span<T, N>(first, static_cast<std::size_t>(kk))};
            g_what = "unchecked_load(it, n) at end";
            const auto d {ul_iter<T, N>(first, kk)};
            for (int i {}; i < N; ++i)
            {
                if (static_cast<B>(c[i]) != static_cast<B>(mk<T>(i)) || static_cast<B>(d[i]) != static_cast<B>(mk<T>(i)))
                {
                    std::printf("VIOLATION: %s N=%d unchecked_load lane %d\n", name, N, i);
                    ++g_bad;
                }
                ++g_checks;
            }
            g_what = "unchecked_store(span) at end";
            us_span<T, N>(src, first, static_cast<std::size_t>(kk));
            g_what = "unchecked_store(it, n) at end";
            us_iter<T, N>(src, first, kk);
        }

        // Range starts right after the leading guard page: [lo, lo + k), with k <= N only
        if (kk <= N)
        {
            for (int i {}; i < N + 4; ++i) { lo[i] = mk<T>(i); }
            g_what = "partial_load(span) at start";
            const auto e {pl_span<T, N>(lo, static_cast<std::size_t>(kk))};
            g_what = "partial_store(span) at start";
            ps_span<T, N>(src, lo, static_cast<std::size_t>(kk));
            for (int i {}; i < N + 4; ++i)
            {
                const auto want {i < kk ? static_cast<B>(src[i]) : static_cast<B>(mk<T>(i))};
                if (static_cast<B>(lo[i]) != want) { std::printf("VIOLATION: %s N=%d k=%d partial_store wrote elem %d\n", name, N, kk, i); ++g_bad; }
                ++g_checks;
            }
            for (int i {}; i < N; ++i)
            {
                const auto want {i < kk ? static_cast<B>(mk<T>(i)) : B{}};
                if (static_cast<B>(e[i]) != want) { std::printf("VIOLATION: %s N=%d k=%d partial_load(start) lane %d\n", name, N, kk, i); ++g_bad; }
                ++g_checks;
            }
        }
    }

    // Zero-length range with a null pointer
    g_what = "partial_load(null, 0)";
    const auto z {pl_iter<T, N>(sn::opaque(static_cast<const T*>(nullptr)), 0)};
    for (int i {}; i < N; ++i) { if (static_cast<B>(z[i]) != B{}) { std::printf("VIOLATION: %s N=%d null load lane %d\n", name, N, i); ++g_bad; } }
    g_what = "partial_store(null, 0)";
    ps_iter<T, N>(src, sn::opaque(static_cast<T*>(nullptr)), 0);
    g_what = "partial_load(it, -1)";
    const auto neg {pl_iter<T, N>(hi, sn::opaque(-1))};
    for (int i {}; i < N; ++i) { if (static_cast<B>(neg[i]) != B{}) { std::printf("VIOLATION: %s N=%d negative load lane %d\n", name, N, i); ++g_bad; } }
    g_what = "partial_store(it, -1)";
    ps_iter<T, N>(src, hi, sn::opaque(-1));

    munmap(base, (data_pages + 2U) * page);
}

template <typename T>
void run_all(const char* name)
{
    run<T, 1>(name); run<T, 2>(name); run<T, 3>(name); run<T, 4>(name); run<T, 5>(name); run<T, 6>(name);
    run<T, 7>(name); run<T, 8>(name); run<T, 9>(name); run<T, 15>(name); run<T, 16>(name); run<T, 17>(name);
    run<T, 31>(name); run<T, 32>(name); run<T, 33>(name); run<T, 63>(name); run<T, 64>(name);
}

int main()
{
    struct sigaction sa {};
    sa.sa_handler = on_fault;
    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGBUS, &sa, nullptr);

    run_all<u8>("u8"); run_all<u16>("u16"); run_all<u32>("u32"); run_all<u64>("u64");
    run_all<i8>("i8"); run_all<i16>("i16"); run_all<i32>("i32"); run_all<i64>("i64");
    run_all<f32>("f32"); run_all<f64>("f64");
    run_all<sat_u16>("sat_u16"); run_all<strict_i32>("strict_i32");

    std::printf("checks=%ld bad=%d\n", g_checks, g_bad);
    return g_bad != 0 ? 1 : 0;
}
