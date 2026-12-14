// HX-01: converting a bounded type to another bounded type with a narrower basis truncates the
// value through the target basis type before validating it, so an out-of-range value is
// returned silently instead of throwing std::domain_error (C.BOUNDED.CONV.2).

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

// Converts from to To; the source value lies outside To's bounds, so std::domain_error is due.
template <class To, class From>
int expect_domain_error(const char* what, const From from, const long long source_value)
{
    try
    {
        const auto to {static_cast<To>(from)};
        std::printf("VIOLATION: %s: source value %lld is outside the target bounds, but the conversion returned %lld\n",
                    what, source_value,
                    static_cast<long long>(
                        static_cast<typename To::basis_type::basis_type>(static_cast<typename To::basis_type>(to))));
        return 1;
    }
    catch (const std::domain_error&)
    {
        std::printf("ok: %s threw std::domain_error\n", what);
        return 0;
    }
}

int main()
{
    auto bad {0};

    // 65580 = 65536 + 44: a u32-based bounded_uint converted to a u8-based one.
    const bounded_uint<0U, 100000U> a {u32 {sn::opaque(65580U)}};
    bad |=
        expect_domain_error<bounded_uint<0U, 255U>>("bounded_uint<0, 100000>{65580} -> bounded_uint<0, 255>", a, 65580);

    // 1749931580 = 0x684DD63C: a u32-based bounded_uint converted to a u16-based one.
    const bounded_uint<70000U, 4000000000U> b {u32 {sn::opaque(1749931580U)}};
    bad |= expect_domain_error<bounded_uint<0U, 65535U>>(
        "bounded_uint<70000, 4000000000>{1749931580} -> bounded_uint<0, 65535>", b, 1749931580);

    // 65541 = 65536 + 5: an i32-based bounded_int converted to an i8-based one.
    const bounded_int<-100000, 100000> c {i32 {sn::opaque(65541)}};
    bad |= expect_domain_error<bounded_int<-100, 100>>("bounded_int<-100000, 100000>{65541} -> bounded_int<-100, 100>",
                                                       c, 65541);

    return bad;
}
