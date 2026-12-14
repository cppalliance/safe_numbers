#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
using boost::int128::uint128;
template <auto V>
[[gnu::noinline]] const void* addr() { const uint128& r {V}; return &r; }
int main()
{
    using band64 = bounded_uint<uint128{1, 0}, uint128{1, UINT64_MAX}>;
    std::printf("alignof(uint128)=%zu sizeof=%zu\n", alignof(uint128), sizeof(uint128));
    std::printf("tpo addresses %p %p %p\n", addr<uint128{1, 0}>(), addr<uint128{1, UINT64_MAX}>(), addr<uint128{7, 9}>());
    const auto m {std::numeric_limits<band64>::max()};
    const auto raw {static_cast<uint128>(m)};
    std::printf("max = %llu:%llu\n", static_cast<unsigned long long>(raw.high), static_cast<unsigned long long>(raw.low));
    return 0;
}
