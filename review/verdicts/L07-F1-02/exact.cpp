// L07-F1-02 validator: exact-arithmetic model of single vs double rounding of a decimal token.
// Uses cpp_int only. No safe_numbers header is included: this checks the claim's expected values.

#include <boost/multiprecision/cpp_int.hpp>
#include <cmath>
#include <cstdio>
#include <string>

using boost::multiprecision::cpp_int;

struct rounded
{
    cpp_int mant;
    int exp;
};

// Rounds num / den (both positive) to p significant bits, nearest, ties to even
static auto round_ratio(const cpp_int& num, const cpp_int& den, const int p) -> rounded
{
    auto e {static_cast<int>(msb(num)) - static_cast<int>(msb(den)) - p};
    for (;;)
    {
        const cpp_int scaled_num {e >= 0 ? num : cpp_int {num << -e}};
        const cpp_int scaled_den {e >= 0 ? cpp_int {den << e} : den};
        cpp_int q {scaled_num / scaled_den};
        const cpp_int r {scaled_num % scaled_den};
        if (q < (cpp_int {1} << (p - 1)))
        {
            --e;
            continue;
        }
        if (q >= (cpp_int {1} << p))
        {
            ++e;
            continue;
        }
        const cpp_int twice {r * 2};
        if (twice > scaled_den || (twice == scaled_den && (q & 1) != 0))
        {
            ++q;
        }
        if (q == (cpp_int {1} << p))
        {
            q >>= 1;
            ++e;
        }
        return rounded {q, e};
    }
}

// Rounds an already binary value mant * 2^exp to p bits
static auto round_again(const rounded& v, const int p) -> rounded
{
    if (v.exp >= 0)
    {
        return round_ratio(cpp_int {v.mant << v.exp}, cpp_int {1}, p);
    }
    return round_ratio(v.mant, cpp_int {1} << -v.exp, p);
}

static auto to_double(const rounded& v) -> double
{
    return std::ldexp(static_cast<double>(v.mant), v.exp);
}

static auto parse(const std::string& token, cpp_int& num, cpp_int& den) -> void
{
    num = 0;
    den = 1;
    auto seen_point {false};
    for (const auto c : token)
    {
        if (c == '.')
        {
            seen_point = true;
            continue;
        }
        num = num * 10 + (c - '0');
        if (seen_point)
        {
            den *= 10;
        }
    }
}

int main()
{
    const char* f32_tokens[] {"1.5", "0.1", "1.0000000596046448", "1.0000001788139343", "0.50000002980232239",
                              "3.0000001192092896", "16777217.000000001"};
    std::printf("float target: token | direct 24 | via 53 | via 64\n");
    for (const auto* t : f32_tokens)
    {
        cpp_int num;
        cpp_int den;
        parse(t, num, den);
        const auto direct {round_ratio(num, den, 24)};
        const auto via53 {round_again(round_ratio(num, den, 53), 24)};
        const auto via64 {round_again(round_ratio(num, den, 64), 24)};
        std::printf("%-22s | %-15a | %-15a | %-15a %s\n", t, to_double(direct), to_double(via53), to_double(via64),
                    (to_double(direct) != to_double(via53) ? "53-DIFFERS " : ""));
    }

    const char* f64_tokens[] {"0.1", "2.718281828459045", "0.939637", "0.374889", "0.575988", "0.580262",
                              "0.484486", "0.152878", "0.459869", "0.242243"};
    std::printf("double target: token | direct 53 | via 64\n");
    for (const auto* t : f64_tokens)
    {
        cpp_int num;
        cpp_int den;
        parse(t, num, den);
        const auto direct {round_ratio(num, den, 53)};
        const auto via64 {round_again(round_ratio(num, den, 64), 53)};
        std::printf("%-22s | %-22a | %-22a %s\n", t, to_double(direct), to_double(via64),
                    (to_double(direct) != to_double(via64) ? "64-DIFFERS" : ""));
    }

    // Frequency of a different double among all six-digit tokens 0.dddddd, 64-bit intermediate
    auto differ {0};
    auto total {0};
    for (auto n {100000}; n < 1000000; ++n)
    {
        const cpp_int num {n};
        const cpp_int den {1000000};
        const auto direct {round_ratio(num, den, 53)};
        const auto via64 {round_again(round_ratio(num, den, 64), 53)};
        ++total;
        if (direct.mant != via64.mant || direct.exp != via64.exp)
        {
            ++differ;
        }
    }
    std::printf("six-digit tokens 0.100000 .. 0.999999: %d of %d differ under a 64-bit intermediate\n", differ, total);
    return 0;
}
