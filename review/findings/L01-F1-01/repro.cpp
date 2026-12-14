// L01-F1-01: operator>> into a type with an 8-bit basis reads a 32-bit temporary and narrows it
// with static_cast, so a number that does not fit is stored truncated with the stream still good
// (C.IO.IN.4 item 1, and item 4 for bounded targets).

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

// Extracts text into a T preset to init. B is the builtin type T converts to.
// exact is the number the text denotes. fits says whether exact is a value of T.
// Returns 1 when a number that does not fit is stored with no fail bit and no exception.
template <class T, class B>
auto check(const char* name, const std::string& text, const long long exact, const bool fits, const B init) -> int
{
    std::istringstream is {text};
    T v {init};
    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        if (fits)
        {
            std::printf("VIOLATION: %s >> \"%s\" threw although the number fits\n", name, text.c_str());
            return 1;
        }

        std::printf("ok: %s >> \"%s\" threw std::domain_error\n", name, text.c_str());
        return 0;
    }

    const auto got {static_cast<long long>(static_cast<B>(v))};

    if (is.fail())
    {
        if (fits)
        {
            std::printf("VIOLATION: %s >> \"%s\" set the fail bit although the number fits\n", name, text.c_str());
            return 1;
        }

        std::printf("ok: %s >> \"%s\" set the fail bit\n", name, text.c_str());
        return 0;
    }

    if (got != exact)
    {
        std::printf("VIOLATION: %s >> \"%s\" stored %lld (exact number %lld), fail bit clear, no exception\n",
                    name, text.c_str(), got, exact);
        return 1;
    }

    std::printf("ok: %s >> \"%s\" stored %lld\n", name, text.c_str(), got);
    return 0;
}

int main()
{
    auto bad {0};
    const std::uint8_t u_init {7};
    const std::int8_t s_init {7};

    // Controls: numbers that fit must be stored unchanged
    bad |= check<u8, std::uint8_t>("u8", "255", 255, true, u_init);
    bad |= check<i8, std::int8_t>("i8", "-128", -128, true, s_init);

    // Unsigned 8-bit targets
    bad |= check<u8, std::uint8_t>("u8", "256", 256, false, u_init);
    bad |= check<u8, std::uint8_t>("u8", "300", 300, false, u_init);
    bad |= check<u8, std::uint8_t>("u8", "4294967295", 4294967295LL, false, u_init);

    // Signed 8-bit targets
    bad |= check<i8, std::int8_t>("i8", "128", 128, false, s_init);
    bad |= check<i8, std::int8_t>("i8", "200", 200, false, s_init);
    bad |= check<i8, std::int8_t>("i8", "-129", -129, false, s_init);
    bad |= check<i8, std::int8_t>("i8", "-200", -200, false, s_init);

    // Policy forms: extraction ignores the policy (C.POLICY.CONV.1)
    bad |= check<sat_u8, std::uint8_t>("sat_u8", "300", 300, false, u_init);
    bad |= check<strict_u8, std::uint8_t>("strict_u8", "300", 300, false, u_init);
    bad |= check<basic_u8<fallback_handler>, std::uint8_t>("basic_u8<handler>", "300", 300, false, u_init);
    bad |= check<sat_i8, std::int8_t>("sat_i8", "200", 200, false, s_init);

    // Bounded targets with an 8-bit basis: the low 8 bits of an out-of-domain number
    // land inside [Min, Max], so the domain check never sees the real number
    bad |= check<bounded_uint<0U, 200U>, std::uint8_t>("bounded_uint<0U, 200U>", "300", 300, false, u_init);
    bad |= check<bounded_uint<0U, 200U>, std::uint8_t>("bounded_uint<0U, 200U>", "456", 456, false, u_init);
    bad |= check<bounded_int<-100, 100>, std::int8_t>("bounded_int<-100, 100>", "300", 300, false, s_init);
    bad |= check<bounded_int<-100, 100>, std::int8_t>("bounded_int<-100, 100>", "-246", -246, false, s_init);

    return bad;
}
