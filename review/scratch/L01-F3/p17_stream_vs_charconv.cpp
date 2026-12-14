// Side check (F1): 128-bit stream extraction / insertion against from_chars / to_chars (verified against cpp_int by L01-F1)
// for tokens at and around the 128-bit limits in dec, hex, oct.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <random>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;

template <typename T>
long run(const char* name, std::mt19937_64& gen, const long n)
{
    long bad {0};
    const int bases[] {10, 16, 8};
    const char digits[] {"0123456789abcdef"};
    for (long i {0}; i < n; ++i)
    {
        const int bi {static_cast<int>(gen() % 3)};
        const int base {bases[bi]};
        // token: optional '-', then len digits; len near the limit for the base
        const int limit_len {base == 10 ? 39 : (base == 16 ? 32 : 43)};
        const int len {static_cast<int>(limit_len - 3 + static_cast<int>(gen() % 6))};
        std::string tok {};
        const bool neg {gen() % 3 == 0};
        if (neg)
        {
            tok += '-';
        }
        const auto mode {gen() % 4};
        for (int k {0}; k < len; ++k)
        {
            int dgt {static_cast<int>(gen() % static_cast<unsigned>(base))};
            if (mode == 0) { dgt = base - 1; }
            if (mode == 1 && k == 0) { dgt = 1 + static_cast<int>(gen() % 3); }
            if (mode == 2) { dgt = (k == 0) ? 1 : (gen() % 8 == 0 ? static_cast<int>(gen() % static_cast<unsigned>(base)) : 0); }
            tok += digits[dgt];
        }
        if (neg && std::string {name} == "u128")
        {
            continue; // documented exception
        }
        T a {};
        const auto r {boost::charconv::from_chars(tok.data(), tok.data() + tok.size(), a, base)};
        const bool ok_fc {r.ec == std::errc {}};
        std::istringstream is {tok};
        if (base == 16) { is >> std::hex; }
        if (base == 8) { is >> std::oct; }
        T b {};
        is >> b;
        const bool ok_is {!is.fail()};
        if (ok_fc != ok_is || (ok_fc && a != b))
        {
            if (++bad <= 10)
            {
                std::printf("DIFF %s base %d token [%s]: from_chars ok %d, stream ok %d\n", name, base, tok.c_str(), static_cast<int>(ok_fc), static_cast<int>(ok_is));
            }
        }
        if (ok_fc)
        {
            char buf[140];
            const auto t {boost::charconv::to_chars(buf, buf + 140, a, base)};
            std::ostringstream os {};
            if (base == 16) { os << std::hex; }
            if (base == 8) { os << std::oct; }
            os << a;
            if (os.str() != std::string {buf, t.ptr})
            {
                if (++bad <= 10)
                {
                    std::printf("OUT DIFF %s base %d: to_chars [%.*s] stream [%s]\n", name, base, static_cast<int>(t.ptr - buf), buf, os.str().c_str());
                }
            }
        }
    }
    std::printf("%s: %ld tokens, %ld differences\n", name, n, bad);
    return bad;
}

int main()
{
    std::mt19937_64 gen {20261215};
    run<u128>("u128", gen, 600000);
    run<i128>("i128", gen, 600000);
    return 0;
}
