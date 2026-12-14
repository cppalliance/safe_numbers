// L03-F4-05: the conversion operators accept a _BitInt target (a Clang extension in C++) and
// test the range only when sizeof(target) < sizeof(basis), so a target with the same size and
// fewer value bits receives the value truncated, with no error.
//
// -DSN_PROBE_BITINT: a TU without the library that only uses _BitInt. run.sh uses it to find out
//                    whether the compiler has the type in C++ at all.
// default:           control (std::uint8_t target) plus the _BitInt conversions.

#ifdef SN_PROBE_BITINT

int main()
{
    const unsigned _BitInt(7) x {1};
    return static_cast<int>(x) - 1;
}

#else

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <exception>
#include <stdexcept>

#include "oracle/opaque.hpp"

using namespace boost::safe_numbers;

namespace
{

// Converts src to Target, whose largest value is target_max (2^bits - 1, given by the caller so
// that the check does not depend on std::numeric_limits of an extension type). The contract outcome
// for a value above that maximum is an exception; a returned value that differs from the source is
// the violation.
template <typename Target, typename Source>
int check(const char* what, const Source src, const long long src_value, const long long target_max)
{
    try
    {
        const auto got {static_cast<long long>(static_cast<Target>(src))};
        if (got != src_value)
        {
            std::printf("VIOLATION: %s: source value %lld, maximum of the target %lld, returned %lld and no exception\n",
                        what, src_value, target_max, got);
            return 1;
        }
        if (src_value > target_max)
        {
            std::printf("VIOLATION: %s: source value %lld above the maximum of the target %lld, no exception\n",
                        what, src_value, target_max);
            return 1;
        }
    }
    catch (const std::exception&)
    {
        if (src_value <= target_max)
        {
            std::printf("VIOLATION: %s: source value %lld fits the target (maximum %lld) but the conversion threw\n",
                        what, src_value, target_max);
            return 1;
        }
    }
    return 0;
}

} // namespace

int main()
{
    auto bad {0};

    // Control: a narrower standard target is checked.
    bad += check<std::uint8_t>("control: static_cast<std::uint8_t>(u32 {200})", u32 {sn::opaque(std::uint32_t {200})}, 200, 255);
    bad += check<std::uint8_t>("control: static_cast<std::uint8_t>(u32 {300})", u32 {sn::opaque(std::uint32_t {300})}, 300, 255);
    if (bad != 0)
    {
        return 2;
    }

    // In range: the value is preserved.
    bad += check<unsigned _BitInt(7)>("static_cast<unsigned _BitInt(7)>(u8 {100})", u8 {sn::opaque(std::uint8_t {100})}, 100, 127);

    // Above the maximum of the target, same sizeof as the basis.
    bad += check<unsigned _BitInt(7)>("static_cast<unsigned _BitInt(7)>(u8 {200})", u8 {sn::opaque(std::uint8_t {200})}, 200, 127);
    bad += check<unsigned _BitInt(17)>("static_cast<unsigned _BitInt(17)>(u32 {200000})", u32 {sn::opaque(std::uint32_t {200000})}, 200000, 131071);
    bad += check<_BitInt(7)>("static_cast<_BitInt(7)>(i8 {100})", i8 {sn::opaque(std::int8_t {100})}, 100, 63);
    bad += check<unsigned _BitInt(7)>("static_cast<unsigned _BitInt(7)>(bounded_uint<0U, 255U> {200})",
                                      bounded_uint<0U, 255U> {sn::opaque(std::uint8_t {200})}, 200, 127);

    return bad == 0 ? 0 : 1;
}

#endif
