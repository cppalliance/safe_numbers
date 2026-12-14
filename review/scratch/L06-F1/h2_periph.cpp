// H2: value channels around bounded integers: to_chars, from_chars, <<, >>, std::format, std::hash, bit functions
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/format.hpp>
#include <boost/safe_numbers/functional.hpp>
#include <boost/safe_numbers/bit.hpp>
#include "oracle/adapt.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include <sstream>
#include <iomanip>
#include <format>
#include <cstdio>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
using big = boost::multiprecision::cpp_int;
namespace so = sn::oracle;

static long failures {};
static long cases {};

static void fail(const char* type, const char* what, const big& v, const std::string& got, const std::string& want)
{
    if (failures < 40) { std::printf("VIOLATION: %s %s value=%s got=[%s] want=[%s]\n", type, what, v.str().c_str(), got.c_str(), want.c_str()); }
    ++failures;
}

template <class U>
static U build_u(const big& z)
{
    if constexpr (std::is_integral_v<U>) { return static_cast<U>(z); }
    else
    {
        const big u {z < 0 ? big {z + (big {1} << 128)} : z};
        const auto lo {static_cast<std::uint64_t>(u & big {UINT64_MAX})};
        const auto hi {static_cast<std::uint64_t>(u >> 64)};
        if constexpr (std::numeric_limits<U>::is_signed) { return U {static_cast<std::int64_t>(hi), lo}; }
        else { return U {hi, lo}; }
    }
}

static std::string radix_str(big v, const int base)
{
    if (v == 0) { return "0"; }
    const bool neg {v < 0};
    if (neg) { v = -v; }
    std::string s;
    while (v > 0) { const int d {static_cast<int>(v % base)}; s.insert(s.begin(), static_cast<char>(d < 10 ? '0' + d : 'a' + d - 10)); v /= base; }
    if (neg) { s.insert(s.begin(), '-'); }
    return s;
}

template <class T>
static void sweep(const char* name, const big& lo, const big& hi)
{
    using S = typename T::basis_type;
    using U = typename S::basis_type;
    const int bits {static_cast<int>(sizeof(U) * 8)};
    const bool sgn {std::numeric_limits<U>::is_signed};
    std::vector<big> vals {sn::edges::int_edges_z(bits, sgn)};
    for (int d {-3}; d <= 3; ++d) { vals.push_back(lo + d); vals.push_back(hi + d); vals.push_back((lo + hi) / 2 + d); }
    for (const auto& z : vals)
    {
        if (z < lo || z > hi) { continue; }
        ++cases;
        const T x {sn::opaque(T {build_u<U>(z)})};
        // identity
        if (so::to_z(x) != z) { fail(name, "identity", z, so::to_z(x).str(), z.str()); }
        // to_chars in several bases
        for (const int base : {10, 2, 8, 16, 36, 7})
        {
            char buf[200];
            const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), x, base)};
            const std::string got {buf, r.ptr};
            const std::string want {radix_str(z, base)};
            if (r.ec != std::errc {} || got != want) { fail(name, "to_chars", z, got, want); }
            // from_chars round trip into a different starting value
            T y {build_u<U>(lo)};
            const auto fr {boost::charconv::from_chars(got.data(), got.data() + got.size(), y, base)};
            if (fr.ec != std::errc {} || fr.ptr != got.data() + got.size() || so::to_z(y) != z) { fail(name, "from_chars round trip", z, so::to_z(y).str(), z.str()); }
        }
        // stream out and in
        {
            std::ostringstream os;
            os << x;
            if (os.str() != z.str()) { fail(name, "operator<<", z, os.str(), z.str()); }
            std::wostringstream wos;
            wos << x;
            const std::wstring w {wos.str()};
            const std::string ws {w.begin(), w.end()};
            if (ws != z.str()) { fail(name, "wide operator<<", z, ws, z.str()); }
            std::istringstream is {z.str()};
            T y {build_u<U>(hi)};
            is >> y;
            if (is.fail() || so::to_z(y) != z) { fail(name, "operator>> round trip", z, so::to_z(y).str(), z.str()); }
            std::ostringstream os2;
            os2 << std::setw(45) << std::setfill('*') << std::left << x;
            std::string want {z.str()};
            want.resize(45, '*');
            if (os2.str() != want) { fail(name, "operator<< setw", z, os2.str(), want); }
        }
        // std::format
        {
            const std::string f {std::format("{}", x)};
            if (f != z.str()) { fail(name, "std::format {}", z, f, z.str()); }
            const std::string fx {std::format("{:x}", x)};
            if (fx != radix_str(z, 16)) { fail(name, "std::format {:x}", z, fx, radix_str(z, 16)); }
            const std::string fb {std::format("{:b}", x)};
            if (fb != radix_str(z, 2)) { fail(name, "std::format {:b}", z, fb, radix_str(z, 2)); }
            const std::string fw {std::format("{:*<45}", x)};
            std::string want {z.str()};
            want.resize(45, '*');
            if (fw != want) { fail(name, "std::format {:*<45}", z, fw, want); }
            const std::string fp {std::format("{:+}", x)};
            const std::string wantp {(z >= 0 ? "+" : "") + z.str()};
            if (fp != wantp) { fail(name, "std::format {:+}", z, fp, wantp); }
        }
        // hash
        {
            const auto h {std::hash<T> {}(x)};
            const auto hu {std::hash<U> {}(build_u<U>(z))};
            if (h != hu) { fail(name, "std::hash", z, std::to_string(h), std::to_string(hu)); }
        }
        // bit functions (unsigned only)
        if constexpr (!std::numeric_limits<U>::is_signed)
        {
            int width {};
            int pop {};
            int tz {bits};
            for (int i {}; i < bits; ++i)
            {
                if (((z >> i) & 1) != 0) { width = i + 1; ++pop; if (tz == bits) { tz = i; } }
            }
            int lone {};
            for (int i {bits - 1}; i >= 0 && ((z >> i) & 1) != 0; --i) { ++lone; }
            int tone {};
            for (int i {}; i < bits && ((z >> i) & 1) != 0; ++i) { ++tone; }
            const auto chk {[&](const char* what, const long got, const long want)
            {
                if (got != want) { fail(name, what, z, std::to_string(got), std::to_string(want)); }
            }};
            chk("bit_width", bit_width(x), width);
            chk("has_single_bit", has_single_bit(x), pop == 1);
            chk("popcount", popcount(x), pop);
            chk("countl_zero", countl_zero(x), bits - width);
            chk("countr_zero", countr_zero(x), tz);
            chk("countl_one", countl_one(x), lone);
            chk("countr_one", countr_one(x), tone);
            // bit_floor when the result is in the domain
            if (z != 0)
            {
                const big fl {big {1} << (width - 1)};
                if (fl >= lo && fl <= hi)
                {
                    const big got {so::to_z(bit_floor(x))};
                    if (got != fl) { fail(name, "bit_floor", z, got.str(), fl.str()); }
                }
                const big ce {pop == 1 ? fl : big {fl << 1}};
                if (ce >= lo && ce <= hi)
                {
                    const big got {so::to_z(bit_ceil(x))};
                    if (got != ce) { fail(name, "bit_ceil", z, got.str(), ce.str()); }
                }
            }
        }
        // numeric_limits
        if (so::to_z(std::numeric_limits<T>::min()) != lo || so::to_z(std::numeric_limits<T>::max()) != hi ||
            so::to_z(std::numeric_limits<T>::lowest()) != lo)
        {
            fail(name, "numeric_limits", z, "", "");
        }
    }
}

#define SWEEP(lo, hi, ...) sweep<__VA_ARGS__>(#__VA_ARGS__, big {lo}, big {hi})

int main()
{
    using boost::int128::uint128;
    using boost::int128::int128;
    const big two64 {big {1} << 64};
    SWEEP(0, 255, bounded_uint<0U, 255U>);
    SWEEP(0, 100, bounded_uint<0U, 100U>);
    SWEEP(1, 2, bounded_uint<1U, 2U>);
    SWEEP(200, 255, bounded_uint<200U, 255U>);
    SWEEP(0, 256, bounded_uint<0U, 256U>);
    SWEEP(255, 65535, bounded_uint<255U, 65535U>);
    SWEEP(0, 65536, bounded_uint<0U, 65536U>);
    SWEEP(70000, 4000000000U, bounded_uint<70000U, 4000000000U>);
    SWEEP(0, 4294967295U, bounded_uint<0U, 4294967295U>);
    SWEEP(0, 4294967296ULL, bounded_uint<0ULL, 4294967296ULL>);
    SWEEP(1, UINT64_MAX, bounded_uint<1ULL, UINT64_MAX>);
    SWEEP(0, UINT64_MAX, bounded_uint<0ULL, UINT64_MAX>);
    sweep<bounded_uint<uint128 {0}, uint128 {1, 0}>>("bounded_uint<0, 2^64>", 0, two64);
    sweep<bounded_uint<uint128 {0}, uint128 {UINT64_MAX, UINT64_MAX}>>("bounded_uint<0, 2^128-1>", 0, (big {1} << 128) - 1);
    sweep<bounded_uint<uint128 {1, 5}, uint128 {UINT64_MAX, UINT64_MAX - 1}>>("bounded_uint<2^64+5, 2^128-2>", two64 + 5, (big {1} << 128) - 2);
    SWEEP(-128, 127, bounded_int<-128, 127>);
    SWEEP(-100, 100, bounded_int<-100, 100>);
    SWEEP(-5, -1, bounded_int<-5, -1>);
    SWEEP(0, 127, bounded_int<0, 127>);
    SWEEP(-129, 127, bounded_int<-129, 127>);
    SWEEP(-128, 128, bounded_int<-128, 128>);
    SWEEP(-32768, 32767, bounded_int<-32768, 32767>);
    SWEEP(-32769, 0, bounded_int<-32769, 0>);
    SWEEP(INT32_MIN, INT32_MAX, bounded_int<INT32_MIN, INT32_MAX>);
    SWEEP(-2147483649LL, 2147483648LL, bounded_int<-2147483649LL, 2147483648LL>);
    SWEEP(INT64_MIN, INT64_MAX, bounded_int<INT64_MIN, INT64_MAX>);
    SWEEP(INT64_MIN + 1, INT64_MAX - 1, bounded_int<INT64_MIN + 1, INT64_MAX - 1>);
    sweep<bounded_int<int128 {INT64_MIN, 0}, int128 {INT64_MAX, UINT64_MAX}>>("bounded_int<i128 min, i128 max>", -(big {1} << 127), (big {1} << 127) - 1);
    sweep<bounded_int<int128 {-1, 0}, int128 {1, 0}>>("bounded_int<-2^64, 2^64>", -two64, two64);
    std::printf("cases=%ld failures=%ld\n", cases, failures);
    return failures ? 1 : 0;
}
