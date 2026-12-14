// Validator reach probe for L01-F2-01: the `port` type of examples/charconv.cpp:79.
// Prints what from_chars does for text a port parser will meet. Always exits 0.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <system_error>

using namespace boost::safe_numbers;

int main()
{
    using port = bounded_uint<1u, 65535u>;

    for (const char* text : {"443", "abc", "", "0", "65536", "70000", " 80", "+80", "-1"})
    {
        port v {std::uint16_t {8080}};

        try
        {
            const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v)};
            std::printf("port <- \"%s\": returned ec=%d value=%u\n", text, static_cast<int>(r.ec),
                        static_cast<unsigned>(static_cast<std::uint16_t>(v)));
        }
        catch (const std::domain_error& e)
        {
            std::printf("port <- \"%s\": threw std::domain_error(\"%s\") value=%u\n", text, e.what(),
                        static_cast<unsigned>(static_cast<std::uint16_t>(v)));
        }
    }

    return 0;
}
