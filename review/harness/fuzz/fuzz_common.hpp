// Shared pieces of the fuzz targets: a byte reader, edge-biased decoders, the violation
// reporter, and (unless SN_LIBFUZZER is defined) a standalone seeded random driver.
//
// Standalone:  <bin> [seconds] [seed]    random inputs; aborts at the first violation
//              <bin> --replay <hex bytes>  re-runs one input (the INPUT: line of a violation)
// libFuzzer:   built by fuzz/run.sh with -DSN_LIBFUZZER under clang-fuzz
// SN_FUZZ_SKIP="C.X.Y.1,C.Z.W.2" disables the checks of the listed clauses (for known findings).

#ifndef SN_HARNESS_FUZZ_COMMON_HPP
#define SN_HARNESS_FUZZ_COMMON_HPP

#include "oracle/edge_values.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size);

namespace sn::fuzz
{

using big = boost::multiprecision::cpp_int;

struct reader
{
    const std::uint8_t* p;
    std::size_t n;

    std::uint8_t u8()
    {
        if (n == 0)
        {
            return 0;
        }
        --n;
        return *p++;
    }

    std::uint64_t u64()
    {
        std::uint64_t v {0};
        for (int i {0}; i < 8; ++i)
        {
            v = (v << 8) | u8();
        }
        return v;
    }
};

// Exact value for an integer of the given width: an edge value most of the time, else raw bits.
inline big pick_int(reader& r, const int bits, const bool is_signed)
{
    static std::map<std::pair<int, bool>, std::vector<big>> cache {};
    auto& e {cache[{bits, is_signed}]};
    if (e.empty())
    {
        e = sn::edges::int_edges_z(bits, is_signed);
    }
    const auto sel {r.u8()};
    if (sel < 176)
    {
        const auto i {(static_cast<std::size_t>(sel) << 8 | r.u8()) % e.size()};
        return e[i];
    }
    big v {0};
    for (int i {0}; i < bits; i += 64)
    {
        v = (v << 64) | big {r.u64()};
    }
    v &= (big {1} << bits) - 1;
    if (is_signed && v >= (big {1} << (bits - 1)))
    {
        v -= big {1} << bits;
    }
    if (sel >= 240)
    {
        v >>= (sel - 240) * (bits / 16); // small magnitudes
    }
    return v;
}

// Float bit pattern: an edge value most of the time, else raw bits.
template <class U>
U pick_float_bits(reader& r)
{
    constexpr auto& e {sn::edges::float_edges<std::conditional_t<sizeof(U) == 4, float, double>>};
    const auto sel {r.u8()};
    if (sel < 160)
    {
        return static_cast<U>(e[sel % (sizeof(e) / sizeof(e[0]))]);
    }
    return static_cast<U>(r.u64());
}

inline bool skipped(const char* clause)
{
    const char* s {std::getenv("SN_FUZZ_SKIP")};
    return s != nullptr && std::strstr(s, clause) != nullptr;
}

// The input being run by the standalone driver (printed with a violation).
inline const std::uint8_t* g_input {nullptr};
inline std::size_t g_input_size {0};

// Prints the violation and the input, then aborts (libFuzzer keeps the input as a crash file).
[[noreturn]] inline void violation(const char* clause, const std::string& what)
{
    std::printf("VIOLATION: [%s] %s\n", clause, what.c_str());
    if (g_input != nullptr)
    {
        std::printf("INPUT:");
        for (std::size_t i {0}; i < g_input_size; ++i)
        {
            std::printf(" %02x", g_input[i]);
        }
        std::printf("\n");
    }
    std::fflush(stdout);
    std::abort();
}

// Built with -DSN_FUZZ_PLANT (selftest only), plant() corrupts an observation whenever the two
// operands are equal, so the target must report a VIOLATION within seconds.
#ifdef SN_FUZZ_PLANT
inline constexpr bool planted {true};
#else
inline constexpr bool planted {false};
#endif

template <class Observation>
Observation plant(Observation ob, const bool equal_operands)
{
    if (planted && equal_operands)
    {
        ob.exc_type += "-planted";
        ob.value += 1;
        ob.fbits ^= 1U;
        ob.flag = !ob.flag;
        ++ob.handler_calls;
    }
    return ob;
}

// Checks one clause: a non-empty err is a violation unless the clause is skipped.
inline void expect_ok(const char* clause, const std::string& err)
{
    if (!err.empty() && !skipped(clause))
    {
        violation(clause, err);
    }
}

} // namespace sn::fuzz

#ifndef SN_LIBFUZZER

// Standalone driver: random buffers of 1..96 bytes until the time budget is spent.
// "--replay 2f ad f1 ..." runs one input given as hex bytes (the INPUT: line of a violation).
int main(int argc, char** argv)
{
    if (argc > 1 && std::strcmp(argv[1], "--replay") == 0)
    {
        std::vector<std::uint8_t> in {};
        for (int i {2}; i < argc; ++i)
        {
            in.push_back(static_cast<std::uint8_t>(std::strtoul(argv[i], nullptr, 16)));
        }
        sn::fuzz::g_input = in.data();
        sn::fuzz::g_input_size = in.size();
        LLVMFuzzerTestOneInput(in.data(), in.size());
        std::printf("FUZZ: replayed %zu bytes, no violation\n", in.size());
        return 0;
    }
    const double seconds {argc > 1 ? std::atof(argv[1]) : 10.0};
    const std::uint64_t seed {argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 20261211ULL};
    std::mt19937_64 rng {seed};
    std::uint8_t buf[96];
    const auto start {std::chrono::steady_clock::now()};
    std::uint64_t iters {0};
    for (;;)
    {
        const auto n {static_cast<std::size_t>(1 + rng() % sizeof(buf))};
        for (std::size_t i {0}; i < n; ++i)
        {
            buf[i] = static_cast<std::uint8_t>(rng());
        }
        sn::fuzz::g_input = buf;
        sn::fuzz::g_input_size = n;
        LLVMFuzzerTestOneInput(buf, n);
        ++iters;
        if ((iters & 1023) == 0 &&
            std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() > seconds)
        {
            break;
        }
    }
    std::printf("FUZZ: %llu inputs, seed %llu, no violation\n", static_cast<unsigned long long>(iters),
                static_cast<unsigned long long>(seed));
    return 0;
}

#endif // SN_LIBFUZZER

#endif // SN_HARNESS_FUZZ_COMMON_HPP
