#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <format>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
#ifdef WIDE
    const auto s {std::format("{:L}", u128 {boost::int128::uint128 {1234567ULL}})};
#else
    const auto s {std::format("{:L}", u64 {1234567ULL})};
#endif
    std::puts(s.c_str());
    return 0;
}
