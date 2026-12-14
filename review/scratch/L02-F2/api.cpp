// Valid-usage compile and run sweep on the 128-bit types and their policy forms.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/safe_numbers/format.hpp>
#include <algorithm>
#include <array>
#include <cstdio>
#include <format>
#include <functional>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <unordered_set>
#include <vector>

using namespace boost::safe_numbers;
using U = boost::int128::uint128;
using I = boost::int128::int128;

struct wrap_handler
{
    template <class T>
    constexpr auto on_error(error_kind, const T value, const char*) const noexcept -> T { return value; }
};

static int fails {0};
#define CHECK(c) do { if (!(c)) { std::printf("VIOLATION: %s (line %d)\n", #c, __LINE__); ++fails; } } while (0)

template <class T>
void common(const char* name)
{
    using B = typename T::basis_type;
    std::printf("-- %s\n", name);
    std::vector<T> v {T {B {3}}, T {B {1}}, T {B {2}}};
    std::sort(v.begin(), v.end());
    CHECK(v[0] == T {B {1}});
    std::ranges::sort(v, std::greater<> {});
    CHECK(v[0] == T {B {3}});
    CHECK(std::accumulate(v.begin(), v.end(), T {}) == T {B {6}});
    CHECK(std::min(v[0], v[1]) == T {B {2}});
    CHECK(std::max(v[0], v[1]) == T {B {3}});
    CHECK(std::clamp(v[0], v[2], v[1]) == T {B {2}});
    std::unordered_set<T> us {v.begin(), v.end()};
    CHECK(us.size() == 3);
    std::set<T> s {v.begin(), v.end()};
    CHECK(s.size() == 3);
    std::array<T, 4> arr {};
    std::iota(arr.begin(), arr.end(), T {B {5}});
    CHECK(arr[3] == T {B {8}});
    CHECK(std::inner_product(v.begin(), v.end(), v.begin(), T {}) == T {B {14}});
    const std::reference_wrapper<const T> r0 {v[0]};
    const std::reference_wrapper<const T> r1 {v[1]};
    CHECK(r0 + r1 == T {B {5}});
    CHECK(r0 * r1 == T {B {6}});
    CHECK(r0 / r1 == T {B {1}});
    CHECK(r0 % r1 == T {B {1}});
    CHECK(r0 - r1 == T {B {1}});
    CHECK(r0 > r1);
    std::ostringstream os {};
    os << v[0];
    CHECK(os.str() == "3");
    std::istringstream is {"41"};
    T in {};
    is >> in;
    CHECK(in == T {B {41}});
    CHECK(std::format("{}", v[0]) == "3");
    CHECK(std::format("{:>4}", v[0]) == "   3");
    char buf[64] {};
    const auto tc {boost::charconv::to_chars(buf, buf + sizeof(buf), v[0])};
    CHECK(tc.ec == std::errc {} && tc.ptr == buf + 1 && buf[0] == '3');
    T parsed {};
    const char txt[] {"77"};
    const auto fc {boost::charconv::from_chars(txt, txt + 2, parsed)};
    CHECK(fc.ec == std::errc {} && parsed == T {B {77}});
    CHECK(std::numeric_limits<T>::max() == T {std::numeric_limits<B>::max()});
    CHECK(std::numeric_limits<T>::min() == T {std::numeric_limits<B>::min()});
    CHECK(std::numeric_limits<T>::lowest() == T {std::numeric_limits<B>::lowest()});
    CHECK(std::hash<T> {}(v[0]) == std::hash<T> {}(T {B {3}}));
    CHECK(abs_diff(v[0], v[2]) == T {B {2}});
    CHECK(gcd(T {B {12}}, T {B {18}}) == T {B {6}});
    CHECK(lcm(T {B {4}}, T {B {6}}) == T {B {12}});
    CHECK(midpoint(T {B {1}}, T {B {4}}) == T {B {2}});
    CHECK(to_le(v[0]) == v[0]);
    CHECK(from_le(v[0]) == v[0]);
    CHECK(from_le_bytes<T>(std::span<const std::byte, 16> {to_le_bytes(v[0])}) == v[0]);
    CHECK(from_ne_bytes<T>(std::span<const std::byte, 16> {to_ne_bytes(v[0])}) == v[0]);
    std::mt19937_64 gen {42};
    boost::random::uniform_int_distribution<T> dist {T {B {1}}, T {B {6}}};
    const auto d {dist(gen)};
    CHECK(d >= T {B {1}} && d <= T {B {6}});
    CHECK(saturating_add(v[0], v[1]) == T {B {5}});
    CHECK(checked_mul(v[0], v[1]).value() == T {B {6}});
    CHECK(overflowing_sub(v[0], v[1]).first == T {B {1}});
    CHECK(add<overflow_policy::checked>(v[0], v[1]).value() == T {B {5}});
    T c {v[0]};
    c += v[1];
    c -= v[2];
    c *= v[0];
    c /= v[1];
    c %= v[0];
    ++c;
    c++;
    --c;
    c--;
    CHECK(c == T {B {0}});
    constexpr T ce {T {B {40}} + T {B {2}}};
    CHECK(ce == T {B {42}});
}

template <class T>
void unsigned_only()
{
    using B = typename T::basis_type;
    const T x {B {40}};
    CHECK(isqrt(x) == T {B {6}});
    CHECK(ipow(T {B {2}}, T {B {10}}) == T {B {1024}});
    CHECK(ilog2(x) == 5 && ilog10(x) == 1 && ilog(x, T {B {3}}) == 3);
    CHECK(div_ceil(x, T {B {6}}) == T {B {7}});
    CHECK(next_multiple_of(x, T {B {6}}) == T {B {42}});
    CHECK(is_power_2(T {B {64}}) && is_power_10(T {B {100}}));
    CHECK(remove_trailing_zeros(T {B {4200}}).trimmed_number == B {42});
    CHECK(bit_ceil(x) == T {B {64}} && bit_floor(x) == T {B {32}} && bit_width(x) == 6 && popcount(x) == 2);
    CHECK(has_single_bit(T {B {64}}) && countl_zero(x) == 122 && countr_zero(x) == 3 && countl_one(x) == 0 && countr_one(x) == 0);
    CHECK(rotl(x, 1) == T {B {80}} && rotr(x, 1) == T {B {20}});
    CHECK(byteswap(byteswap(x)) == x && bitswap(bitswap(x)) == x);
    CHECK(to_be(from_be(x)) == x);
    CHECK(from_be_bytes<T>(std::span<const std::byte, 16> {to_be_bytes(x)}) == x);
    CHECK((x << T {B {2}}) == T {B {160}} && (x >> T {B {2}}) == T {B {10}});
    CHECK((x & T {B {8}}) == T {B {8}} && (x | T {B {1}}) == T {B {41}} && (x ^ x) == T {} && ~~x == x);
    CHECK(saturating_shl(x, T {B {1}}) == T {B {80}} && checked_shr(x, T {B {1}}).value() == T {B {20}});
    CHECK(std::format("{:#x}", x) == "0x28" && std::format("{:b}", x) == "101000");
}

template <class T>
void signed_only()
{
    using B = typename T::basis_type;
    const T x {B {-40}};
    CHECK(-x == T {B {40}});
    CHECK(+x == x);
    CHECK(abs_diff(x, T {B {2}}) == T {B {42}});
    CHECK(x / T {B {7}} == T {B {-5}} && x % T {B {7}} == T {B {-5}});
    CHECK(gcd(x, T {B {12}}) == T {B {4}});
    CHECK(midpoint(x, T {B {-37}}) == T {B {-39}});
    CHECK(std::format("{}", x) == "-40" && std::format("{:+}", -x) == "+40");
    std::istringstream is {"-41"};
    T in {};
    is >> in;
    CHECK(in == T {B {-41}});
    char buf[64] {};
    const auto tc {boost::charconv::to_chars(buf, buf + sizeof(buf), x)};
    CHECK(tc.ec == std::errc {} && std::string(buf, tc.ptr) == "-40");
}

int main()
{
    common<u128>("u128");
    common<sat_u128>("sat_u128");
    common<strict_u128>("strict_u128");
    common<basic_u128<wrap_handler>>("basic_u128<H>");
    common<i128>("i128");
    common<sat_i128>("sat_i128");
    common<strict_i128>("strict_i128");
    common<basic_i128<wrap_handler>>("basic_i128<H>");
    unsigned_only<u128>();
    unsigned_only<sat_u128>();
    unsigned_only<strict_u128>();
    unsigned_only<basic_u128<wrap_handler>>();
    signed_only<i128>();
    signed_only<sat_i128>();
    signed_only<strict_i128>();
    signed_only<basic_i128<wrap_handler>>();
    std::printf("fails=%d\n", fails);
    return fails != 0 ? 1 : 0;
}
