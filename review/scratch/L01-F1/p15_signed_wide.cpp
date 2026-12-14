// Probe: out-of-range text into 16, 32 and 64-bit signed and unsigned targets
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <sstream>
#include <cstdio>

using namespace boost::safe_numbers;

template <class T, class B>
void probe(const char* tn, const char* text)
{
    std::istringstream is {text};
    T v {B {7}};
    is >> v;
    std::printf("%-4s \"%s\" -> value=%lld fail=%d\n", tn, text, static_cast<long long>(static_cast<B>(v)), static_cast<int>(is.fail()));
}

int main()
{
    probe<u16, std::uint16_t>("u16", "65536");
    probe<u16, std::uint16_t>("u16", "70000");
    probe<i16, std::int16_t>("i16", "32768");
    probe<i16, std::int16_t>("i16", "40000");
    probe<i16, std::int16_t>("i16", "-32769");
    probe<i16, std::int16_t>("i16", "65535");
    probe<i16, std::int16_t>("i16", "65536");
    probe<u32, std::uint32_t>("u32", "4294967296");
    probe<i32, std::int32_t>("i32", "2147483648");
    probe<i32, std::int32_t>("i32", "3000000000");
    probe<i32, std::int32_t>("i32", "-2147483649");
    probe<u64, std::uint64_t>("u64", "18446744073709551616");
    probe<i64, std::int64_t>("i64", "9223372036854775808");
    probe<i64, std::int64_t>("i64", "-9223372036854775809");
    return 0;
}
