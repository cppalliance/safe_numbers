// Probe: scope of the write past last in shortest scientific/general float to_chars.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstring>
#include <map>
#include <random>
#include <string>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

template <typename T, typename B>
void sweep(const char* tname, std::mt19937_64& rng, int count)
{
    std::map<std::string, long> hist;
    long over {0};
    long tried {0};
    std::size_t maxpast {0};
    for (int i = 0; i < count; ++i)
    {
        B raw;
        if (i % 2 == 0)
        {
            std::uint64_t bits {rng()};
            std::memcpy(&raw, &bits, sizeof(raw));
        }
        else
        {
            raw = static_cast<B>(static_cast<double>(rng() % 100000000) / 1000.0);
        }
        if (raw != raw) { continue; }
        for (const auto fmt : {chars_format::scientific, chars_format::general})
        {
            char big[512];
            const auto r {boost::charconv::to_chars(big, big + sizeof(big), T {raw}, fmt)};
            const auto n {static_cast<std::size_t>(r.ptr - big)};
            int sig {0};
            for (std::size_t k = 0; k < n && big[k] != 'e'; ++k) { if (big[k] >= '0' && big[k] <= '9') { ++sig; } }
            for (std::size_t d = 1; d <= 4 && d < n; ++d)
            {
                ++tried;
                char buf[600];
                std::memset(buf, '#', sizeof(buf));
                const auto r2 {boost::charconv::to_chars(buf, buf + (n - d), T {raw}, fmt)};
                std::size_t past {0};
                for (std::size_t k = 0; k < 20; ++k) { if (buf[n - d + k] != '#') { past = k + 1; } }
                if (past != 0 || r2.ptr > buf + (n - d))
                {
                    ++over;
                    if (past > maxpast) { maxpast = past; }
                    ++hist[std::string {fmt == chars_format::scientific ? "scientific" : "general"} + ", " + std::to_string(sig) + " digits, has 'e': "
                           + (std::memchr(big, 'e', n) ? "yes" : "no") + ", short by " + std::to_string(d)];
                }
            }
        }
    }
    std::printf("%s: %ld overflowing calls of %ld, most bytes past last %zu\n", tname, over, tried, maxpast);
    for (const auto& [k, v] : hist) { std::printf("   %8ld  %s\n", v, k.c_str()); }
}

int main()
{
    std::mt19937_64 rng {99};
    sweep<f64, double>("f64", rng, 200000);
    sweep<f32, float>("f32", rng, 200000);
    return 0;
}
