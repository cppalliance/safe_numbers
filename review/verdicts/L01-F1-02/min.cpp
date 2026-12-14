// Validator minimization for L01-F1-02 (C.IO.IN.2, C.IO.IN.4 item 2).
// A '-' after skipped whitespace must throw std::domain_error when read into an unsigned type.
// Exit 1: a wrapped value was stored with the stream good. Exit 0: contract holds.
// Exit 3: the control or an expectation of this test itself failed.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <stdexcept>

using namespace boost::safe_numbers;

enum class outcome { threw, fail_bit, stored };

// Skips `skip` values, then extracts one more and classifies the result
template <class T, class B>
auto extract(const char* text, const int skip, unsigned long long& stored) -> outcome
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
        return outcome::threw;
    }

    if (is.fail())
    {
        return outcome::fail_bit;
    }

    stored = static_cast<unsigned long long>(static_cast<B>(v));
    return outcome::stored;
}

int main()
{
    auto violations {0};
    unsigned long long got {};

    // Control: '-' at the first position throws, so the throw path is live in this build
    if (extract<u32, std::uint32_t>("-5", 0, got) != outcome::threw)
    {
        std::printf("TEST-ERROR: control u32 >> \"-5\" did not throw\n");
        return 3;
    }

    // Reference: the builtin type wraps here, which is what the safe type must not do
    {
        std::istringstream is {" -5"};
        std::uint32_t raw {7};
        is >> raw;
        std::printf("builtin uint32_t >> \" -5\": value %u, fail %d\n", static_cast<unsigned>(raw), static_cast<int>(is.fail()));
    }

    // 2^32 - 5 == 4294967291
    if (extract<u32, std::uint32_t>(" -5", 0, got) == outcome::stored)
    {
        std::printf("VIOLATION: u32 >> \" -5\" stored %llu (wrapped %s), stream good, no exception\n",
                    got, got == 4294967291ULL ? "yes" : "no");
        ++violations;
    }

    // Second value of a whitespace-separated list
    if (extract<u32, std::uint32_t>("10 -5", 1, got) == outcome::stored)
    {
        std::printf("VIOLATION: u32 second value of \"10 -5\" stored %llu (wrapped %s), stream good, no exception\n",
                    got, got == 4294967291ULL ? "yes" : "no");
        ++violations;
    }

    // 2^64 - 1 == 18446744073709551615, after a newline separator
    if (extract<u64, std::uint64_t>("10\n-1", 1, got) == outcome::stored)
    {
        std::printf("VIOLATION: u64 second value of \"10\\n-1\" stored %llu (wrapped %s), stream good, no exception\n",
                    got, got == 18446744073709551615ULL ? "yes" : "no");
        ++violations;
    }

    // 8-bit path reads a 32-bit temporary: (2^32 - 5) mod 256 == 251
    if (extract<u8, std::uint8_t>("\t-5", 0, got) == outcome::stored)
    {
        std::printf("VIOLATION: u8 >> \"\\t-5\" stored %llu (wrapped %s), stream good, no exception\n",
                    got, got == 251ULL ? "yes" : "no");
        ++violations;
    }

    // Policy form: extraction must throw whatever the policy (C.POLICY.CONV.1)
    if (extract<sat_u32, std::uint32_t>(" -5", 0, got) == outcome::stored)
    {
        std::printf("VIOLATION: sat_u32 >> \" -5\" stored %llu (wrapped %s), stream good, no exception\n",
                    got, got == 4294967291ULL ? "yes" : "no");
        ++violations;
    }

    // Bounded: 2^32 - 4294967286 == 10, inside [0, 100000], so the domain check cannot catch it
    if (extract<bounded_uint<0U, 100000U>, std::uint32_t>(" -4294967286", 0, got) == outcome::stored)
    {
        std::printf("VIOLATION: bounded_uint<0U, 100000U> >> \" -4294967286\" stored %llu (wrapped %s), stream good, no exception\n",
                    got, got == 10ULL ? "yes" : "no");
        ++violations;
    }

    // Informational only: u128 goes through Boost.Int128 extraction
    {
        const auto r {extract<u128, boost::int128::uint128>(" -5", 0, got)};
        std::printf("info: u128 >> \" -5\": %s\n",
                    r == outcome::threw ? "threw std::domain_error" : (r == outcome::fail_bit ? "fail bit, no exception" : "stored a value"));
    }

    std::printf("violations: %d\n", violations);
    return violations != 0 ? 1 : 0;
}
