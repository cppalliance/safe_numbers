// L01-F1-02: operator>> into an unsigned type tests only is.peek() for '-', so a negative number
// that follows whitespace (which formatted extraction skips) is read by the standard unsigned
// extraction, which negates modulo 2^N. The wrapped value is stored with the stream still good
// (C.IO.IN.2, C.IO.IN.4 item 2).

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

struct fallback_handler
{
    template <class T>
    constexpr auto on_error(error_kind, T fallback, const char*) const noexcept -> T
    {
        return fallback;
    }
};

// Shows tab and newline as escapes
auto visible(const std::string& text) -> std::string
{
    std::string out {};
    for (const auto c : text)
    {
        if (c == '\t')
        {
            out += "\\t";
        }
        else if (c == '\n')
        {
            out += "\\n";
        }
        else
        {
            out += c;
        }
    }
    return out;
}

// Extracts skip values and then one more from text. The last number in text is negative,
// so the last extraction must throw std::domain_error (C.IO.IN.2).
// Returns 1 when it stores a value with no fail bit and no exception.
template <class T, class B>
auto check(const char* name, const std::string& text, const int skip = 0) -> int
{
    std::istringstream is {text};
    T v {B {7}};
    for (auto i {0}; i < skip; ++i)
    {
        is >> v;
    }

    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        std::printf("ok: %s >> \"%s\" threw std::domain_error\n", name, visible(text).c_str());
        return 0;
    }

    const auto got {static_cast<unsigned long long>(static_cast<B>(v))};

    if (is.fail())
    {
        // Not the property under test: the negative number was reported, but not by the exception
        std::printf("note: %s >> \"%s\" set the fail bit, no std::domain_error\n", name, visible(text).c_str());
        return 0;
    }

    std::printf("VIOLATION: %s >> \"%s\" stored %llu, fail bit clear, no exception\n",
                name, visible(text).c_str(), got);
    return 1;
}

int main()
{
    auto bad {0};

    // Control: a '-' at the first position throws
    bad |= check<u32, std::uint32_t>("u32", "-5");

    // A '-' after a space, a tab or a newline
    bad |= check<u16, std::uint16_t>("u16", " -5");
    bad |= check<u16, std::uint16_t>("u16", "\t-5");
    bad |= check<u16, std::uint16_t>("u16", "\n-5");
    bad |= check<u32, std::uint32_t>("u32", " -5");
    bad |= check<u32, std::uint32_t>("u32", "\t-5");
    bad |= check<u32, std::uint32_t>("u32", "\n-5");
    bad |= check<u64, std::uint64_t>("u64", " -5");
    bad |= check<u64, std::uint64_t>("u64", "\t-5");
    bad |= check<u64, std::uint64_t>("u64", "\n-5");
    bad |= check<u8, std::uint8_t>("u8", " -5");

    // The second of two whitespace-separated values: the stream is positioned at the space
    bad |= check<u32, std::uint32_t>("u32 (second value)", "10 -5", 1);
    bad |= check<u64, std::uint64_t>("u64 (second value)", "10\n-1", 1);

    // Policy forms: extraction ignores the policy (C.POLICY.CONV.1)
    bad |= check<sat_u32, std::uint32_t>("sat_u32", " -5");
    bad |= check<strict_u32, std::uint32_t>("strict_u32", " -5");
    bad |= check<basic_u32<fallback_handler>, std::uint32_t>("basic_u32<handler>", " -5");

    // Bounded target: -4294967286 wraps to 10, which lies inside [0, 100000]
    bad |= check<bounded_uint<0U, 100000U>, std::uint32_t>("bounded_uint<0U, 100000U>", " -4294967286");

    // u128 goes through the Boost.Int128 extraction, which rejects the '-': reported, not wrapped
    bad |= check<u128, boost::int128::uint128>("u128", " -5");

    return bad;
}
