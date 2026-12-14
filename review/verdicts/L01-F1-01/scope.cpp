// Scope check for L01-F1-01: do the wider integer targets report a number one past the limit?
// Prints one line per case. Always returns 0: this is evidence for the verdict, not a reproducer.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <sstream>
#include <stdexcept>

using namespace boost::safe_numbers;

template <class T>
auto probe(const char* name, const char* text) -> void
{
    std::istringstream is {text};
    T v {};
    auto threw {false};

    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        threw = true;
    }

    std::ostringstream os {};
    os << v;
    std::printf("%-4s >> %-22s threw=%d fail=%d prints=%s\n", name, text,
                static_cast<int>(threw), static_cast<int>(is.fail()), os.str().c_str());
}

int main()
{
    probe<u16>("u16", "65536");
    probe<i16>("i16", "32768");
    probe<i16>("i16", "-32769");
    probe<u32>("u32", "4294967296");
    probe<i32>("i32", "2147483648");
    probe<i32>("i32", "-2147483649");
    probe<u64>("u64", "18446744073709551616");
    probe<i64>("i64", "9223372036854775808");
    probe<i64>("i64", "-9223372036854775809");

    return 0;
}
