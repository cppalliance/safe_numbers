// L01-F1-06 validator minimization. No harness oracle headers.
// C.CHARCONV.FROM.3 (a): a failed from_chars leaves the output argument unmodified.
// Exit 0: contract holds. Exit 1: output argument changed by a failed parse. Exit 3: a precondition
// of the test (ec, ptr, or the raw Boost.Charconv control) is not what the literals below expect.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cmath>
#include <cstdio>
#include <system_error>

using boost::safe_numbers::f64;

int main()
{
    auto violated {false};
    auto precondition_failed {false};

    // Control: raw Boost.Charconv into a plain double. Expected to leave 1.5 in both cases.
    {
        const char text[] = "xyz";
        auto plain {1.5};
        const auto r {boost::charconv::from_chars(text, text + 3, plain)};
        if (r.ec != std::errc::invalid_argument || r.ptr != text || plain != 1.5)
        {
            std::printf("PRECONDITION: raw charconv \"xyz\": ptr offset %d, value %g\n", static_cast<int>(r.ptr - text), plain);
            precondition_failed = true;
        }
    }
    {
        const char text[] = "1e400";
        auto plain {1.5};
        const auto r {boost::charconv::from_chars(text, text + 5, plain)};
        if (r.ec != std::errc::result_out_of_range || r.ptr != text + 5 || plain != 1.5)
        {
            std::printf("PRECONDITION: raw charconv \"1e400\": ptr offset %d, value %g\n", static_cast<int>(r.ptr - text), plain);
            precondition_failed = true;
        }
    }

    // Case 1: no character matches the pattern. Expected: invalid_argument, ptr == first, value 1.5.
    {
        const char text[] = "xyz";
        f64 value {1.5};
        const auto r {boost::charconv::from_chars(text, text + 3, value)};
        if (r.ec != std::errc::invalid_argument || r.ptr != text)
        {
            std::printf("PRECONDITION: f64 \"xyz\": unexpected ec or ptr (offset %d)\n", static_cast<int>(r.ptr - text));
            precondition_failed = true;
        }
        const auto raw {static_cast<double>(value)};
        const auto same_by_cast {raw == 1.5};
        const auto same_by_op {value == f64 {1.5}};
        if (!same_by_cast || !same_by_op)
        {
            std::printf("VIOLATION: f64 {1.5}, from_chars(\"xyz\") -> invalid_argument, value now %g (signbit %d), expected 1.5\n",
                        raw, static_cast<int>(std::signbit(raw)));
            violated = true;
        }
    }

    // Case 2: the pattern matches but the number exceeds DBL_MAX. Expected: result_out_of_range,
    // ptr == first + 5, value 1.5.
    {
        const char text[] = "1e400";
        f64 value {1.5};
        const auto r {boost::charconv::from_chars(text, text + 5, value)};
        if (r.ec != std::errc::result_out_of_range || r.ptr != text + 5)
        {
            std::printf("PRECONDITION: f64 \"1e400\": unexpected ec or ptr (offset %d)\n", static_cast<int>(r.ptr - text));
            precondition_failed = true;
        }
        const auto raw {static_cast<double>(value)};
        const auto same_by_cast {raw == 1.5};
        const auto same_by_op {value == f64 {1.5}};
        if (!same_by_cast || !same_by_op)
        {
            std::printf("VIOLATION: f64 {1.5}, from_chars(\"1e400\") -> result_out_of_range, value now %g (signbit %d), expected 1.5\n",
                        raw, static_cast<int>(std::signbit(raw)));
            violated = true;
        }
    }

    if (precondition_failed)
    {
        return 3;
    }

    return violated ? 1 : 0;
}
