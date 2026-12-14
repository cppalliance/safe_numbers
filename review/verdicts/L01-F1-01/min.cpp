// L01-F1-01 minimized by the validator. No harness headers.
// C.IO.IN.4 (1): a number that does not fit the target must set the fail bit or throw
// std::domain_error. (4): a bounded target must throw std::domain_error.
// The stored value is read back through operator<< and operator==, not the conversion operator.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

// What one extraction did: exception, fail bit, and the value printed back with operator<<
struct outcome
{
    bool threw;
    bool failed;
    std::string printed;
};

template <class T>
auto extract(const char* text, T& v) -> outcome
{
    std::istringstream is {text};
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

    return outcome{threw, is.fail(), os.str()};
}

int main()
{
    auto bad {0};

    // Control 1: the standard library reads "300" as 300 with the stream good
    {
        std::istringstream is {"300"};
        std::uint32_t raw {7U};
        is >> raw;

        if (is.fail() || raw != 300U)
        {
            std::printf("SETUP: builtin uint32_t >> \"300\" did not give 300\n");
            return 2;
        }
    }

    // Control 2: the standard library rejects a number one past the limit of a 16-bit target
    {
        std::istringstream is {"65536"};
        std::uint16_t raw {7U};
        is >> raw;

        if (!is.fail())
        {
            std::printf("SETUP: builtin uint16_t >> \"65536\" did not set the fail bit\n");
            return 2;
        }
    }

    // Control 3: a number that fits is stored unchanged
    {
        u8 v {std::uint8_t{7}};
        const auto r {extract("255", v)};

        if (r.threw || r.failed || r.printed != "255" || !(v == u8{std::uint8_t{255}}))
        {
            std::printf("SETUP: u8 >> \"255\" did not store 255\n");
            return 2;
        }
    }

    // Control 4: the 16-bit library type reports a number one past its limit
    {
        u16 v {std::uint16_t{7}};
        const auto r {extract("65536", v)};

        if (!r.threw && !r.failed)
        {
            std::printf("SETUP: u16 >> \"65536\" was not reported\n");
            return 2;
        }
    }

    // Control 5: a bounded target throws when the low 8 bits are also outside the domain
    {
        bounded_uint<0U, 200U> v {std::uint8_t{7}};
        const auto r {extract("201", v)};

        if (!r.threw)
        {
            std::printf("SETUP: bounded_uint<0U, 200U> >> \"201\" did not throw\n");
            return 2;
        }
    }

    // Case 1: 300 > 255, and 300 = 256 + 44
    {
        u8 v {std::uint8_t{7}};
        const auto r {extract("300", v)};

        if (!r.threw && !r.failed)
        {
            std::printf("VIOLATION: u8 >> \"300\": no exception, fail bit clear, value prints as %s, v == u8{44} is %d\n",
                        r.printed.c_str(), static_cast<int>(v == u8{std::uint8_t{44}}));
            bad = 1;
        }
    }

    // Case 2: 200 > 127, and 200 - 256 = -56
    {
        i8 v {std::int8_t{7}};
        const auto r {extract("200", v)};

        if (!r.threw && !r.failed)
        {
            std::printf("VIOLATION: i8 >> \"200\": no exception, fail bit clear, value prints as %s, v == i8{-56} is %d\n",
                        r.printed.c_str(), static_cast<int>(v == i8{std::int8_t{-56}}));
            bad = 1;
        }
    }

    // Case 3: -200 < -128, and -200 + 256 = 56
    {
        i8 v {std::int8_t{7}};
        const auto r {extract("-200", v)};

        if (!r.threw && !r.failed)
        {
            std::printf("VIOLATION: i8 >> \"-200\": no exception, fail bit clear, value prints as %s, v == i8{56} is %d\n",
                        r.printed.c_str(), static_cast<int>(v == i8{std::int8_t{56}}));
            bad = 1;
        }
    }

    // Case 4: saturating policy form, same text as case 1
    {
        sat_u8 v {std::uint8_t{7}};
        const auto r {extract("300", v)};

        if (!r.threw && !r.failed)
        {
            std::printf("VIOLATION: sat_u8 >> \"300\": no exception, fail bit clear, value prints as %s\n",
                        r.printed.c_str());
            bad = 1;
        }
    }

    // Case 5: bounded target, 300 > 200 must throw std::domain_error
    {
        static_assert(sizeof(bounded_uint<0U, 200U>) == 1U, "expected an 8-bit basis");

        bounded_uint<0U, 200U> v {std::uint8_t{7}};
        const auto r {extract("300", v)};

        if (!r.threw)
        {
            std::printf("VIOLATION: bounded_uint<0U, 200U> >> \"300\": no exception, fail bit %s, value prints as %s\n",
                        r.failed ? "set" : "clear", r.printed.c_str());
            bad = 1;
        }
    }

    if (bad == 0)
    {
        std::printf("ok: every out-of-range extraction was reported\n");
    }

    return bad;
}
