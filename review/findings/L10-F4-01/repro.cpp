// L10-F4-01: bounded_int accepts floating-point bounds.
// bounded_int.adoc:14 limits the bounds to "any signed integer type" (C.BOUNDED.BOUNDTYPES.1).
// One build per form (-DSN_FORM=n). A form that builds prints VIOLATION and returns 1.
// SN_FORM 0 is the positive control (integer bounds). SN_FORM 100 and 101 are negative controls.

#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace boost::safe_numbers;

#ifndef SN_FORM
#define SN_FORM 0
#endif

int main()
{
#if SN_FORM == 0
    // Positive control: the documented form with signed integer bounds
    using bounded = bounded_int<-1, 1>;
    const bounded x {std::int8_t {0}};
    return static_cast<std::int8_t>(x) == 0 ? 0 : 2;
#elif SN_FORM == 100
    // Negative control: bool bounds are rejected (C.BOUNDED.TYPE.1)
    using bounded = bounded_int<false, true>;
    return static_cast<int>(sizeof(bounded));
#elif SN_FORM == 101
    // Negative control: the unsigned twin rejects floating-point bounds
    using bounded = bounded_uint<0.0, 1.0>;
    return static_cast<int>(sizeof(bounded));
#elif SN_FORM == 1
    using bounded = bounded_int<-1.0, 1.0>;
    const bounded x {std::int8_t {0}};
    std::printf("VIOLATION: bounded_int<-1.0, 1.0> (double bounds) compiles; basis_type is i8: %d, holds %d\n",
                static_cast<int>(std::is_same_v<bounded::basis_type, i8>),
                static_cast<int>(static_cast<std::int8_t>(x)));
    return 1;
#elif SN_FORM == 2
    using bounded = bounded_int<-1.0F, 1.0F>;
    const bounded x {std::int8_t {0}};
    std::printf("VIOLATION: bounded_int<-1.0F, 1.0F> (float bounds) compiles, holds %d\n",
                static_cast<int>(static_cast<std::int8_t>(x)));
    return 1;
#elif SN_FORM == 3
    using bounded = bounded_int<-1.0L, 1.0L>;
    const bounded x {std::int8_t {0}};
    std::printf("VIOLATION: bounded_int<-1.0L, 1.0L> (long double bounds) compiles, holds %d\n",
                static_cast<int>(static_cast<std::int8_t>(x)));
    return 1;
#elif SN_FORM == 4
    // The declared domain is [0.5, 1.5]; the only integer in it is 1
    using bounded = bounded_int<0.5, 1.5>;
    const bounded x {std::int8_t {0}};
    std::printf("VIOLATION: bounded_int<0.5, 1.5> compiles and accepts 0, which is below Min = 0.5 "
                "(holds %d; numeric_limits min() is %d, max() is %d)\n",
                static_cast<int>(static_cast<std::int8_t>(x)),
                static_cast<int>(static_cast<std::int8_t>(std::numeric_limits<bounded>::min())),
                static_cast<int>(static_cast<std::int8_t>(std::numeric_limits<bounded>::max())));
    return 1;
#elif SN_FORM == 5
    // No integer lies in [0.2, 0.8]
    using bounded = bounded_int<0.2, 0.8>;
    const bounded x {std::int8_t {0}};
    std::printf("VIOLATION: bounded_int<0.2, 0.8> compiles and holds %d, although no integer is in [0.2, 0.8]\n",
                static_cast<int>(static_cast<std::int8_t>(x)));
    return 1;
#elif SN_FORM == 6
    using bounded = bounded_int<-1, 1.5>;
    const bounded x {std::int8_t {1}};
    std::printf("VIOLATION: bounded_int<-1, 1.5> (int and double bounds) compiles, holds %d\n",
                static_cast<int>(static_cast<std::int8_t>(x)));
    return 1;
#else
#error "unknown SN_FORM"
#endif
}
