// H4: bounded -> bounded conversion matrix (C.BOUNDED.CONV.2). Failures are split by whether the target
// basis is narrower than the source basis (HX-01, known) or not (would be new).
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include "oracle/adapt.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <string>
#include <vector>
#include <tuple>
#include <typeinfo>

using namespace boost::safe_numbers;
using big = boost::multiprecision::cpp_int;
namespace so = sn::oracle;
using boost::int128::uint128;
using boost::int128::int128;

static long cases {}, known {}, fresh {};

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

template <class From, class To>
static void pair()
{
    using FU = typename From::basis_type::basis_type;
    using TU = typename To::basis_type::basis_type;
    const big flo {so::to_z(std::numeric_limits<From>::min())}, fhi {so::to_z(std::numeric_limits<From>::max())};
    const big tlo {so::to_z(std::numeric_limits<To>::min())}, thi {so::to_z(std::numeric_limits<To>::max())};
    const bool narrower {sizeof(TU) < sizeof(FU)};
    std::vector<big> vals {sn::edges::int_edges_z(static_cast<int>(sizeof(FU) * 8), std::numeric_limits<FU>::is_signed)};
    for (int d {-3}; d <= 3; ++d)
    {
        vals.push_back(flo + d); vals.push_back(fhi + d); vals.push_back(tlo + d); vals.push_back(thi + d);
        // values congruent to target-domain values modulo the target width
        const big m {big {1} << (sizeof(TU) * 8)};
        vals.push_back(tlo + m + d); vals.push_back(thi + m + d); vals.push_back(tlo - m + d); vals.push_back(thi + 3 * m + d);
    }
    for (const auto& z : vals)
    {
        if (z < flo || z > fhi) { continue; }
        ++cases;
        const From x {sn::opaque(From {build_u<FU>(z)})};
        const bool in {z >= tlo && z <= thi};
        std::string got;
        try
        {
            const To y {static_cast<To>(x)};
            const big r {so::to_z(y)};
            if (in && r == z) { continue; }
            got = "value " + r.str();
        }
        catch (const std::domain_error&)
        {
            if (!in) { continue; }
            got = "std::domain_error";
        }
        catch (const std::exception& e)
        {
            got = std::string {"other exception: "} + e.what();
        }
        if (narrower) { ++known; }
        else
        {
            ++fresh;
            if (fresh < 30) { std::printf("VIOLATION: %s -> %s value %s: got %s, want %s\n", typeid(From).name(), typeid(To).name(), z.str().c_str(), got.c_str(), in ? z.str().c_str() : "std::domain_error"); }
        }
    }
}

template <class... Ts>
struct list {};

template <class From, class... Ts>
static void row(list<Ts...>) { (pair<From, Ts>(), ...); }

template <class... Ts>
static void matrix(list<Ts...> l) { (row<Ts>(l), ...); }

int main()
{
    matrix(list<
        bounded_uint<0U, 255U>, bounded_uint<0U, 100U>, bounded_uint<1U, 2U>, bounded_uint<200U, 255U>, bounded_uint<5U, 250U>,
        bounded_uint<0U, 256U>, bounded_uint<255U, 65535U>, bounded_uint<0U, 65535U>, bounded_uint<300U, 400U>,
        bounded_uint<0U, 65536U>, bounded_uint<70000U, 4000000000U>, bounded_uint<0U, 4294967295U>, bounded_uint<44U, 100000U>,
        bounded_uint<0ULL, 4294967296ULL>, bounded_uint<1ULL, UINT64_MAX>, bounded_uint<0ULL, UINT64_MAX>, bounded_uint<0ULL, 5000000000ULL>,
        bounded_uint<uint128 {0}, uint128 {1, 0}>, bounded_uint<uint128 {0}, uint128 {UINT64_MAX, UINT64_MAX}>,
        bounded_uint<uint128 {1, 5}, uint128 {UINT64_MAX, UINT64_MAX - 1}>, bounded_uint<uint128 {7}, uint128 {2, 300}>,
        bounded_uint<uint128 {0}, uint128 {100}>, bounded_uint<static_cast<unsigned char>(3), static_cast<unsigned short>(60000)>>{});
    matrix(list<
        bounded_int<-128, 127>, bounded_int<-100, 100>, bounded_int<-5, -1>, bounded_int<0, 127>, bounded_int<-128, 0>, bounded_int<1, 2>,
        bounded_int<-129, 127>, bounded_int<-128, 128>, bounded_int<-32768, 32767>, bounded_int<-300, -200>, bounded_int<200, 300>,
        bounded_int<-32769, 0>, bounded_int<0, 32768>, bounded_int<INT32_MIN, INT32_MAX>, bounded_int<-100000, 100000>,
        bounded_int<-2147483649LL, 2147483648LL>, bounded_int<INT64_MIN, INT64_MAX>, bounded_int<INT64_MIN + 1, INT64_MAX - 1>,
        bounded_int<-5000000000LL, -4000000000LL>, bounded_int<0LL, 5000000000LL>,
        bounded_int<int128 {INT64_MIN, 0}, int128 {INT64_MAX, UINT64_MAX}>, bounded_int<int128 {-1, 0}, int128 {1, 0}>,
        bounded_int<int128 {-2, 0}, int128 {-1, 5}>, bounded_int<int128 {-7}, int128 {9}>,
        bounded_int<static_cast<signed char>(-3), static_cast<short>(3000)>>{});
    std::printf("cases=%ld known(HX-01, narrower target basis)=%ld fresh=%ld\n", cases, known, fresh);
    return fresh ? 1 : 0;
}
