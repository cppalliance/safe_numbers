// Bit-level signaling-NaN obligation (verification.adoc:126, floats.why:51-54):
// every pattern with an all-ones exponent, in both operand positions, against a partner set,
// for + - * /. Handler kind and value against the harness float oracle.
#include <boost/safe_numbers/floats.hpp>
#include "oracle/float_oracle.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <mutex>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace boost::safe_numbers;
namespace fp = sn::fp;

std::mutex g_print {};
std::atomic<long long> g_cases {0};
std::atomic<long long> g_bad {0};

const char* kind_name(const error_kind k)
{
    switch (k)
    {
        case error_kind::overflow: return "overflow";
        case error_kind::underflow: return "underflow";
        case error_kind::divide_by_zero: return "divide_by_zero";
        case error_kind::nan_operation: return "nan_operation";
        case error_kind::invalid_operation: return "invalid_operation";
        default: return "?";
    }
}

template <class F, class H>
[[gnu::noinline]] H apply_h(const fp::fop o, const H a, const H b)
{
    switch (o)
    {
        case fp::fop::add: return a + b;
        case fp::fop::sub: return a - b;
        case fp::fop::mul: return a * b;
        default: return a / b;
    }
}

template <class F, class S>
[[gnu::noinline]] S apply_s(const fp::fop o, const S a, const S b)
{
    switch (o)
    {
        case fp::fop::add: return a + b;
        case fp::fop::sub: return a - b;
        case fp::fop::mul: return a * b;
        default: return a / b;
    }
}

template <class F, class H>
void one_handler(const fp::fop o, const fp::bits_t<F> ab, const fp::bits_t<F> bb)
{
    const auto e {fp::evaluate<F>(o, ab, bb)};
    sn::reset_record();
    const H r {apply_h<F, H>(o, H {fp::from_bits<F>(ab)}, H {fp::from_bits<F>(bb)})};
    const auto rb {fp::bits_of(static_cast<F>(r))};
    const int calls {sn::record().calls};
    const std::string got {calls == 0 ? "" : kind_name(sn::record().last.kind)};
#ifdef PLANT_SNAN
    // Planted fault: treat the signaling NaN with the largest payload as quiet
    const bool planted {((ab & fp::layout<F>::frac) == fp::layout<F>::quiet - 1 && fp::is_nan<F>(ab) && !fp::is_snan<F>(bb)) ||
                        ((bb & fp::layout<F>::frac) == fp::layout<F>::quiet - 1 && fp::is_nan<F>(bb) && !fp::is_snan<F>(ab))};
    const std::string want {planted ? "nan_operation" : fp::expected_handler_kind(e.cat)};
#else
    const std::string want {fp::expected_handler_kind(e.cat)};
#endif
    const bool value_ok {fp::same_value<F>(rb, fp::bits_of(e.r))};
    ++g_cases;
    if (got != want || !value_ok || calls > 1)
    {
        if (g_bad++ < 40)
        {
            const std::lock_guard<std::mutex> lock {g_print};
            std::printf("MISMATCH handler %s a=0x%llx b=0x%llx native=0x%llx got=0x%llx want-kind=%s got-kind=%s calls=%d\n",
                        fp::to_string(o), static_cast<unsigned long long>(ab), static_cast<unsigned long long>(bb),
                        static_cast<unsigned long long>(fp::bits_of(e.r)), static_cast<unsigned long long>(rb),
                        want.c_str(), got.c_str(), calls);
        }
    }
}

template <class F, class S>
void one_throw(const fp::fop o, const fp::bits_t<F> ab, const fp::bits_t<F> bb)
{
    const auto e {fp::evaluate<F>(o, ab, bb)};
    std::string thrown {};
    std::string what {};
    bool value_ok {true};
    try
    {
        const S r {apply_s<F, S>(o, S {fp::from_bits<F>(ab)}, S {fp::from_bits<F>(bb)})};
        value_ok = fp::same_value<F>(fp::bits_of(static_cast<F>(r)), fp::bits_of(e.r));
    }
    catch (const std::overflow_error& x) { thrown = "std::overflow_error"; what = x.what(); }
    catch (const std::underflow_error& x) { thrown = "std::underflow_error"; what = x.what(); }
    catch (const std::domain_error& x) { thrown = "std::domain_error"; what = x.what(); }
    catch (...) { thrown = "other"; }
    ++g_cases;
    const std::string want {fp::expected_exception(e.cat)};
    const std::string want_msg {fp::expected_message<F>(o, e.cat)};
    if (thrown != want || !value_ok || what != want_msg)
    {
        if (g_bad++ < 40)
        {
            const std::lock_guard<std::mutex> lock {g_print};
            std::printf("MISMATCH throw %s a=0x%llx b=0x%llx want=%s \"%s\" got=%s \"%s\"\n",
                        fp::to_string(o), static_cast<unsigned long long>(ab), static_cast<unsigned long long>(bb),
                        want.c_str(), want_msg.c_str(), thrown.c_str(), what.c_str());
        }
    }
}

template <class F>
std::vector<fp::bits_t<F>> partners()
{
    using bits = fp::bits_t<F>;
    using L = fp::layout<F>;
    const bits one {fp::bits_of(F {1})};
    std::vector<bits> p {
        one, static_cast<bits>(one | L::sign), bits {0}, L::sign,
        L::exp, static_cast<bits>(L::exp | L::sign),                 // +inf, -inf
        static_cast<bits>(L::exp | L::quiet),                        // default qNaN
        static_cast<bits>(L::exp | L::quiet | L::sign | 1),          // -qNaN with payload
        static_cast<bits>(L::exp | 1),                               // sNaN, smallest payload
        static_cast<bits>(L::exp | (L::quiet - 1) | L::sign),        // -sNaN, largest payload
        fp::bits_of(std::numeric_limits<F>::max()),
        fp::bits_of(std::numeric_limits<F>::denorm_min()),
    };
    return p;
}

// All 2^24 f32 patterns with an all-ones exponent (both signs), split over threads
void f32_exhaustive(const unsigned threads, const unsigned step)
{
    using h32 = basic_f32<sn::recording_handler>;
    const auto ps {partners<float>()};
    std::vector<std::thread> pool {};
    for (unsigned t {0}; t < threads; ++t)
    {
        pool.emplace_back([&, t] {
            for (std::uint32_t m {t}; m < (std::uint32_t {1} << 24); m += threads)
            {
                if (step > 1 && (m / threads) % step != 0 && m > 4096 && m < (std::uint32_t {1} << 24) - 4096)
                {
                    continue;
                }
                const std::uint32_t sign {(m >> 23) << 31};
                const std::uint32_t x {sign | 0x7f800000U | (m & 0x7fffffU)};
                for (const auto p : ps)
                {
                    for (const auto o : {fp::fop::add, fp::fop::sub, fp::fop::mul, fp::fop::div})
                    {
                        one_handler<float, h32>(o, x, p);
                        one_handler<float, h32>(o, p, x);
                    }
                }
            }
        });
    }
    for (auto& th : pool)
    {
        th.join();
    }
}

template <class F, class H, class S>
void structured(const int random_count)
{
    using bits = fp::bits_t<F>;
    using L = fp::layout<F>;
    const auto ps {partners<F>()};
    std::vector<bits> xs {};
    for (const bits sign : {bits {0}, L::sign})
    {
        for (const bits quiet : {bits {0}, L::quiet})
        {
            xs.push_back(static_cast<bits>(sign | L::exp | quiet));           // inf or default NaN
            for (int i {0}; i < L::frac_bits - 1; ++i)
            {
                const bits bit {bits {1} << i};
                xs.push_back(static_cast<bits>(sign | L::exp | quiet | bit));             // walking one
                xs.push_back(static_cast<bits>(sign | L::exp | quiet | (bit - 1)));       // low ones
                xs.push_back(static_cast<bits>(sign | L::exp | quiet | ((L::quiet - 1) & ~bit))); // walking zero
            }
            xs.push_back(static_cast<bits>(sign | L::exp | quiet | (L::quiet - 1)));
        }
    }
    std::mt19937_64 rng {0x12f1ULL};
    for (int i {0}; i < random_count; ++i)
    {
        xs.push_back(static_cast<bits>((static_cast<bits>(rng()) & (L::sign | L::frac)) | L::exp));
    }
    int n {0};
    for (const auto x : xs)
    {
        for (const auto p : ps)
        {
            for (const auto o : {fp::fop::add, fp::fop::sub, fp::fop::mul, fp::fop::div})
            {
                one_handler<F, H>(o, x, p);
                one_handler<F, H>(o, p, x);
                // Exceptions are slow: the throwing type on the structured set and a sample
                if (n < 40000)
                {
                    one_throw<F, S>(o, x, p);
                    one_throw<F, S>(o, p, x);
                    n += 2;
                }
            }
        }
    }
}

int main(int argc, char** argv)
{
    const unsigned step {argc > 1 ? static_cast<unsigned>(std::atoi(argv[1])) : 1U};
    const int random_count {argc > 2 ? std::atoi(argv[2]) : 2000000};
    structured<float, basic_f32<sn::recording_handler>, f32>(20000);
    std::printf("f32 structured: cases=%lld bad=%lld\n", g_cases.load(), g_bad.load());
    structured<double, basic_f64<sn::recording_handler>, f64>(random_count);
    std::printf("f64 structured+random: cases=%lld bad=%lld\n", g_cases.load(), g_bad.load());
    f32_exhaustive(12, step);
    std::printf("f32 exhaustive(step %u): cases=%lld bad=%lld\n", step, g_cases.load(), g_bad.load());
    return g_bad.load() != 0 ? 1 : 0;
}
