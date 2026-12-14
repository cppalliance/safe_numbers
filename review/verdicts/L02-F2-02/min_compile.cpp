// L02-F2-02 validator compile probe: the documented form with a literal format string.
// Default: u64 (control, must compile). With -DSUBJECT_128: u128 (documented, so it should compile).

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdio>
#include <format>
#include <string>

using namespace boost::safe_numbers;

int main()
{
#ifdef SUBJECT_128
    const u128 x {boost::int128::uint128 {1234567ULL}};
#else
    const u64 x {1234567ULL};
#endif
    const std::string s {std::format("{:L}", x)};
    std::printf("%s\n", s.c_str());
    return s == "1234567" ? 0 : 1;
}
