// L06-F3-01 validator reproduction. No harness header, no stack-filling helper.
// Part 1 runs in any build. Part 2 is compared across two builds of this TU, made with
// -ftrivial-auto-var-init=zero and =pattern (see run.sh).
// Exit 0: all checks hold. Exit 1: a check failed. Exit 2: a control failed (setup problem).

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <stdexcept>

using namespace boost::safe_numbers;

using small_range = bounded_uint<0U, 20U>;

// One extraction through the library operator, kept out of line so every call has the same frame
template <class T>
[[gnu::noinline]] auto extract(std::istringstream& is, T& v) -> bool
{
    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        return true;
    }
    return false;
}

int main()
{
    auto bad {0};

    // Control 1: the standard extractor leaves its argument alone on an exhausted stream
    {
        std::istringstream is {""};
        std::uint32_t x {7U};
        is >> x;
        std::printf("control builtin: std::uint32_t{7} >> \"\": fail=%d value=%u\n", static_cast<int>(is.fail()), static_cast<unsigned>(x));
        if (!is.fail() || x != 7U)
        {
            std::printf("setup problem: the builtin extraction wrote its argument\n");
            return 2;
        }
    }

    // Part 1: the exhausted stream delivers a number that only the other stream contained
    {
        std::istringstream first {"123456789"};
        std::istringstream second {""};
        u32 a {1U};
        u32 b {7U};
        extract(first, a);
        const auto threw {extract(second, b)};
        const auto got {static_cast<std::uint32_t>(b)};
        std::printf("part 1: u32 a{1} >> \"123456789\" then u32 b{7} >> \"\": a=%u, b: threw=%d fail=%d value=%u\n",
                    static_cast<unsigned>(static_cast<std::uint32_t>(a)), static_cast<int>(threw),
                    static_cast<int>(second.fail()), static_cast<unsigned>(got));
        if (got == 123456789U)
        {
            std::printf("VIOLATION: b holds 123456789, which was parsed from another stream into another object\n");
            bad = 1;
        }
    }

    // Control 2: invalid text into the bounded type. The standard extractor writes 0, which is in [0, 20].
    {
        std::istringstream is {"abc"};
        small_range v {12U};
        const auto threw {extract(is, v)};
        std::printf("control bounded: bounded_uint<0, 20>{12} >> \"abc\": threw=%d fail=%d value=%u\n",
                    static_cast<int>(threw), static_cast<int>(is.fail()), static_cast<unsigned>(static_cast<std::uint8_t>(v)));
        if (threw || !is.fail())
        {
            std::printf("setup problem: the \"abc\" control did not end with the fail bit and no exception\n");
            return 2;
        }
    }

    // Part 2a: exhausted stream into the bounded type. Expected: fail bit, no exception.
    {
        std::istringstream is {""};
        small_range v {12U};
        const auto threw {extract(is, v)};
        std::printf("part 2a: bounded_uint<0, 20>{12} >> \"\": threw=%d fail=%d value=%u\n",
                    static_cast<int>(threw), static_cast<int>(is.fail()), static_cast<unsigned>(static_cast<std::uint8_t>(v)));
        if (threw)
        {
            std::printf("VIOLATION: std::domain_error from an extraction that read no text\n");
            bad = 1;
        }
    }

    // Part 2b: the usual read loop. Expected: two values read, loop ends on the fail bit, no exception.
    {
        std::istringstream is {"12 15"};
        small_range v {0U};
        auto count {0};
        auto threw {false};
        try
        {
            while (is >> v)
            {
                ++count;
            }
        }
        catch (const std::domain_error&)
        {
            threw = true;
        }
        std::printf("part 2b: while (is >> v) over \"12 15\": count=%d threw=%d value=%u\n",
                    count, static_cast<int>(threw), static_cast<unsigned>(static_cast<std::uint8_t>(v)));
        if (threw || count != 2)
        {
            std::printf("VIOLATION: the read loop ended with std::domain_error at end of input\n");
            bad = 1;
        }
    }

    // Part 2c: plain target. The value is printed for the cross-build comparison in run.sh.
    {
        std::istringstream is {""};
        u32 v {7U};
        const auto threw {extract(is, v)};
        std::printf("part 2c: u32{7} >> \"\": threw=%d fail=%d value=%u\n",
                    static_cast<int>(threw), static_cast<int>(is.fail()), static_cast<unsigned>(static_cast<std::uint32_t>(v)));
    }

    return bad;
}
