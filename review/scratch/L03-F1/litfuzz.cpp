// Random decimal digit strings through operator""_u128 / _i128 against cpp_int (runtime calls).
#include <boost/safe_numbers/literals.hpp>
#include "oracle/adapt.hpp"
#include <chrono>
#include <cstdio>
#include <random>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
namespace so = sn::oracle;
using so::big;

int main(int argc, char** argv)
{
    const int seconds {argc > 1 ? std::atoi(argv[1]) : 30};
    std::mt19937_64 gen {20261212};
    const big umax {(big {1} << 128) - 1};
    const big imax {(big {1} << 127) - 1};
    const std::string umax_s {umax.str()};
    const std::string imax_s {imax.str()};
    long n {0};
    long bad {0};
    const auto end {std::chrono::steady_clock::now() + std::chrono::seconds {seconds}};
    while (std::chrono::steady_clock::now() < end)
    {
        for (int k {0}; k < 2000; ++k)
        {
            std::string s;
            const auto mode {gen() % 6};
            if (mode == 0)
            {
                // near the unsigned or signed maximum: mutate the last digits
                s = (gen() & 1U) != 0 ? umax_s : imax_s;
                const auto cut {1 + gen() % 4};
                for (std::size_t i {s.size() - cut}; i < s.size(); ++i) { s[i] = static_cast<char>('0' + gen() % 10); }
            }
            else
            {
                const auto zeros {mode == 1 ? gen() % 50 : 0};
                const auto len {1 + gen() % 42};
                s.assign(zeros, '0');
                for (std::size_t i {0}; i < len; ++i) { s.push_back(static_cast<char>('0' + gen() % 10)); }
            }
            const big v {big {"1" + s} - (big {10} << 0) * 0 - boost::multiprecision::pow(big {10}, static_cast<unsigned>(s.size()))};
            ++n;
            // unsigned
            {
                bool ok {false};
                std::string got;
                try { const auto r {operator""_u128(s.c_str())}; const big rz {so::to_z(r)}; got = rz.str(); ok = v <= umax && rz == v; }
                catch (const std::overflow_error&) { got = "overflow_error"; ok = v > umax; }
                catch (const std::exception& e) { got = e.what(); }
                if (!ok) { ++bad; if (bad < 20) { std::printf("VIOLATION: _u128 \"%s\" -> %s\n", s.c_str(), got.c_str()); } }
            }
            // signed
            {
                bool ok {false};
                std::string got;
                try { const auto r {operator""_i128(s.c_str())}; const big rz {so::to_z(r)}; got = rz.str(); ok = v <= imax && rz == v; }
                catch (const std::overflow_error&) { got = "overflow_error"; ok = v > imax; }
                catch (const std::exception& e) { got = e.what(); }
                if (!ok) { ++bad; if (bad < 20) { std::printf("VIOLATION: _i128 \"%s\" -> %s\n", s.c_str(), got.c_str()); } }
            }
        }
    }
    std::printf("strings=%ld violations=%ld\n", n, bad);
    return bad != 0 ? 1 : 0;
}
