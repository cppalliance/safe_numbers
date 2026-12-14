// H5: non-operator 128-bit surface under ASan, libstdc++ assertions and libc++ hardening
#include <boost/safe_numbers.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#include "oracle/adapt.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#include <span>
#include <sstream>
#include <string>
#include <vector>
#include <format>
#include <functional>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
namespace so = sn::oracle;
using big = boost::multiprecision::cpp_int;

static long long g_cases {0};
static long long g_bad {0};

static void bad(const std::string& what)
{
    ++g_bad;
    if (g_bad < 40) { std::printf("MISMATCH: %s\n", what.c_str()); }
}

static std::vector<big> uvals()
{
    std::vector<big> v;
    const big M {(big{1} << 128) - 1};
    v.push_back(0); v.push_back(M);
    big p {1};
    for (int k {0}; k <= 38; ++k)
    {
        for (int d {-2}; d <= 2; ++d) { const big x {p + d}; if (x >= 0 && x <= M) { v.push_back(x); } }
        for (int m : {2, 3, 5, 7, 9}) { const big x {p * m}; if (x <= M) { v.push_back(x); } }
        p *= 10;
    }
    for (int k {0}; k <= 128; ++k)
    {
        for (int d {-2}; d <= 2; ++d) { const big x {(big{1} << k) + d}; if (x >= 0 && x <= M) { v.push_back(x); } }
    }
    return v;
}

static int digits10_of(const big& x) { return static_cast<int>(x.str().size()); }

template <typename T>
static void text_checks(const big& z)
{
    const T x {so::from_z<T>(z)};
    // to_chars / from_chars with exact-size heap buffers, every base
    for (int base {2}; base <= 36; ++base)
    {
        const std::string ref {z.str(0, base == 10 ? std::ios_base::dec : std::ios_base::dec)};
        char big_buf[140];
        const auto r0 {boost::charconv::to_chars(big_buf, big_buf + sizeof(big_buf), x, base)};
        if (r0.ec != std::errc{}) { bad("to_chars failed with a large buffer"); continue; }
        const auto need {static_cast<std::size_t>(r0.ptr - big_buf)};
        for (std::size_t len {need > 3 ? need - 3 : 0}; len <= need; ++len)
        {
            std::unique_ptr<char[]> heap {new char[len == 0 ? 1 : len]};
            const auto r {boost::charconv::to_chars(heap.get(), heap.get() + len, x, base)};
            ++g_cases;
            if (len < need && r.ec == std::errc{}) { bad("to_chars success with short buffer"); }
            if (len == need)
            {
                if (r.ec != std::errc{} || r.ptr != heap.get() + len || std::memcmp(heap.get(), big_buf, need) != 0) { bad("to_chars exact buffer"); }
                T back {so::from_z<T>(big{1})};
                const auto fr {boost::charconv::from_chars(heap.get(), heap.get() + len, back, base)};
                if (fr.ec != std::errc{} || fr.ptr != heap.get() + len || so::to_z(back) != z) { bad("from_chars round trip base " + std::to_string(base) + " of " + z.str()); }
            }
        }
    }
    // streams
    {
        std::ostringstream os; os << x;
        if (os.str() != z.str()) { bad("operator<< " + z.str() + " gave " + os.str()); }
        std::istringstream is {z.str()};
        T back {};
        is >> back;
        if (!is || so::to_z(back) != z) { bad("operator>> " + z.str()); }
        ++g_cases;
    }
    // std::format
    {
        const std::string f {std::format("{}", x)};
        if (f != z.str()) { bad("format {} " + z.str() + " gave " + f); }
        const std::string g {std::format("{:>45}", x)};
        if (g.size() != 45) { bad("format width"); }
        const std::string h {std::format("{:#x}", x)};
        const std::string b {std::format("{:#b}", x)};
        const std::string o {std::format("{:+#o}", x)};
        static_cast<void>(h); static_cast<void>(b); static_cast<void>(o);
        ++g_cases;
    }
    // hash
    {
        const auto h1 {std::hash<T>{}(x)};
        const auto h2 {std::hash<T>{}(so::from_z<T>(z))};
        if (h1 != h2) { bad("hash"); }
    }
}

static void unsigned_checks()
{
    for (const auto& z : uvals())
    {
        const u128 x {so::from_z<u128>(sn::opaque(z))};
        ++g_cases;
        if (z != 0)
        {
            if (ilog10(x) != digits10_of(z) - 1) { bad("ilog10 " + z.str()); }
            if (ilog2(x) != static_cast<int>(msb(z))) { bad("ilog2 " + z.str()); }
            for (const big& b : {big{2}, big{3}, big{10}, big{255}, (big{1} << 64), (big{1} << 64) + 1, (big{1} << 127), (big{1} << 128) - 1})
            {
                int e {0}; big t {z};
                while (t >= b) { t /= b; ++e; }
                if (ilog(x, so::from_z<u128>(b)) != e) { bad("ilog " + z.str() + " base " + b.str()); }
            }
        }
        const auto rtz {remove_trailing_zeros(x)};
        big t {z}; std::size_t n {0};
        while (t != 0 && t % 10 == 0) { t /= 10; ++n; }
        if (so::to_z(u128{rtz.trimmed_number}) != t || rtz.number_of_removed_zeros != n) { bad("remove_trailing_zeros " + z.str()); }
        const bool p10 {t == 1};
        if (is_power_10(x) != p10) { bad("is_power_10 " + z.str()); }
        if (so::to_z(isqrt(x)) != sqrt(z)) { bad("isqrt " + z.str()); }
        text_checks<u128>(z);
        text_checks<sat_u128>(z);

        // byte conversions through dynamic spans of every size 0..33 on exact-size heap storage
        const auto le {to_le_bytes(x)};
        const auto be {to_be_bytes(x)};
        const auto ne {to_ne_bytes(x)};
        for (std::size_t len {0}; len <= 33; ++len)
        {
            std::unique_ptr<std::byte[]> heap {new std::byte[len == 0 ? 1 : len]};
            for (std::size_t i {0}; i < len; ++i) { heap[i] = le[i % 16]; }
            const std::span<const std::byte> sp {heap.get(), len};
            for (int which {0}; which < 3; ++which)
            {
                ++g_cases;
                try
                {
                    const u128 r {which == 0 ? from_le_bytes<u128>(sp) : which == 1 ? from_be_bytes<u128>(sp) : from_ne_bytes<u128>(sp)};
                    if (len != 16) { bad("from_*_bytes accepted a span of size " + std::to_string(len)); }
                    if (which != 1 && so::to_z(r) != z) { bad("from_le/ne_bytes value " + z.str()); }
                }
                catch (const std::domain_error&)
                {
                    if (len == 16) { bad("from_*_bytes rejected 16 bytes"); }
                }
            }
        }
        {
            const std::span<const std::byte, 16> fb {be};
            const std::span<const std::byte, 16> fl {le};
            const std::span<const std::byte, 16> fn {ne};
            if (so::to_z(from_be_bytes<u128>(fb)) != z || so::to_z(from_le_bytes<u128>(fl)) != z || so::to_z(from_ne_bytes<u128>(fn)) != z) { bad("fixed span round trip " + z.str()); }
        }
    }
}

static void signed_checks()
{
    const big MX {(big{1} << 127) - 1};
    const big MN {-(big{1} << 127)};
    for (const auto& u : uvals())
    {
        for (int s {0}; s < 2; ++s)
        {
            const big z {s == 0 ? u : -u};
            if (z > MX || z < MN) { continue; }
            text_checks<i128>(z);
            const i128 x {so::from_z<i128>(z)};
            const auto le {to_le_bytes(x)};
            const std::span<const std::byte> sp {le.data(), le.size()};
            if (so::to_z(from_le_bytes<i128>(sp)) != z) { bad("i128 from_le_bytes " + z.str()); }
            ++g_cases;
        }
    }
    text_checks<i128>(MN);
    text_checks<sat_i128>(MN);
}

// literal operators called at runtime on the token texts a literal can produce
static void literal_checks()
{
    const std::string max_u {"340282366920938463463374607431768211455"};
    const std::string over_u {"340282366920938463463374607431768211456"};
    const std::string max_i {"170141183460469231731687303715884105727"};
    const std::string over_i {"170141183460469231731687303715884105728"};
    std::vector<std::string> toks {"0", "1", max_u, over_u, max_i, over_i, std::string(1000, '9'), std::string(1000, '0') + "7",
                                   std::string(5000, '1'), "00000000000000000000000000000000000000000000000000340282366920938463463374607431768211455",
                                   "3402823669209384634633746074317682114550", "999999999999999999999999999999999999999"};
    for (const auto& t : toks)
    {
        std::unique_ptr<char[]> heap {new char[t.size() + 1]};
        std::memcpy(heap.get(), t.c_str(), t.size() + 1);
        const big z {t.find_first_not_of('0') == std::string::npos ? big{0} : big{t.substr(t.find_first_not_of('0'))}};
        ++g_cases;
        try
        {
            const u128 r {operator""_u128(heap.get())};
            if (z > (big{1} << 128) - 1) { bad("_u128 accepted out-of-range token of length " + std::to_string(t.size())); }
            else if (so::to_z(r) != z) { bad("_u128 value for token of length " + std::to_string(t.size())); }
        }
        catch (const std::overflow_error&)
        {
            if (z <= (big{1} << 128) - 1) { bad("_u128 overflow_error for in-range token of length " + std::to_string(t.size())); }
        }
        try
        {
            const i128 r {operator""_i128(heap.get())};
            if (z > (big{1} << 127) - 1) { bad("_i128 accepted out-of-range token of length " + std::to_string(t.size())); }
            else if (so::to_z(r) != z) { bad("_i128 value for token of length " + std::to_string(t.size())); }
        }
        catch (const std::overflow_error&)
        {
            if (z <= (big{1} << 127) - 1) { bad("_i128 overflow_error for in-range token of length " + std::to_string(t.size())); }
        }
    }
}

int main()
{
    unsigned_checks();
    signed_checks();
    literal_checks();
    std::printf("cases=%lld bad=%lld\n", g_cases, g_bad);
    return g_bad != 0;
}
