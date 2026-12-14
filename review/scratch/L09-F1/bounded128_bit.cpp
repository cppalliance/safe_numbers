#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
using u128raw = boost::int128::uint128;
using B = bounded_uint<u128raw {0U, 0U}, u128raw {UINT64_C(0x4000000000000000), 0U}>;
int main()
{
    int bad {0};
    const auto chk = [&](const char* what, long long got, long long want) {
        if (got != want) { std::printf("VIOLATION: %s got %lld expected %lld\n", what, got, want); ++bad; }
    };
    const B a {u128raw {0U, 5U}};
    const B b {u128raw {1U, 0U}};                                 // 2^64
    const B c {u128raw {UINT64_C(0x4000000000000000), 0U}};       // 2^126
    const B d {u128raw {UINT64_C(0x3fffffffffffffff), UINT64_MAX}}; // 2^126 - 1
    chk("bit_width(5)", bit_width(a), 3);
    chk("bit_width(2^64)", bit_width(b), 65);
    chk("bit_width(2^126)", bit_width(c), 127);
    chk("countl_zero(5)", countl_zero(a), 125);
    chk("countl_zero(2^64)", countl_zero(b), 63);
    chk("countl_zero(2^126)", countl_zero(c), 1);
    chk("countl_one(2^126-1)", countl_one(d), 0);
    chk("countr_zero(2^64)", countr_zero(b), 64);
    chk("countr_zero(2^126)", countr_zero(c), 126);
    chk("countr_one(2^126-1)", countr_one(d), 126);
    chk("countr_one(5)", countr_one(a), 1);
    chk("popcount(2^126-1)", popcount(d), 126);
    chk("popcount(5)", popcount(a), 2);
    chk("has_single_bit(2^64)", has_single_bit(b), 1);
    chk("has_single_bit(5)", has_single_bit(a), 0);
    chk("bit_floor(2^126-1)==2^125", bit_floor(d) == B {u128raw {UINT64_C(0x2000000000000000), 0U}}, 1);
    chk("bit_ceil(2^64)==2^64", bit_ceil(b) == b, 1);
    chk("bit_ceil(2^126-1)==2^126", bit_ceil(d) == c, 1);
    chk("abs_diff(2^126, 2^64)", abs_diff(c, b) == B {u128raw {UINT64_C(0x3fffffffffffffff), 0U}}, 1);
    chk("div_ceil(2^126, 2^64)", div_ceil(c, b) == B {u128raw {0U, UINT64_C(0x4000000000000000)}}, 1);
    std::printf("violations %d\n", bad);
    return bad == 0 ? 0 : 1;
}
