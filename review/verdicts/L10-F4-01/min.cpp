// L10-F4-01, validator minimization. No harness headers.
// bounded_int.adoc:14: the bounds are "of any signed integer type" (C.BOUNDED.BOUNDTYPES.1).
// Default build: the TU must be rejected. If it builds, that is the violation and main returns 1.
// -DMIN_CONTROL=1: integer bounds, must build and return 0.
// -DMIN_CONTROL=2: bool bounds, must be rejected.
// -DMIN_CONTROL=3: bounded_uint with double bounds, must be rejected.
// -DMIN_CONTROL=4: bounded_int<0, 0>, must be rejected (Max > Min rule).

#include <boost/safe_numbers/bounded_integers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;

#ifndef MIN_CONTROL
#define MIN_CONTROL 0
#endif

#if MIN_CONTROL == 0

// Returns 1 when T{v} is accepted, 0 when it throws std::domain_error
template <typename T>
auto accepts(const std::int8_t v) -> int
{
    try
    {
        const T x {v};
        return static_cast<std::int8_t>(x) == v ? 1 : -1;
    }
    catch (const std::domain_error&)
    {
        return 0;
    }
}

int main()
{
    // Each alias names a type the docs exclude: double, float, long double and mixed bounds
    using double_bounds = bounded_int<-1.0, 1.0>;
    using float_bounds = bounded_int<-1.0F, 1.0F>;
    using long_double_bounds = bounded_int<-1.0L, 1.0L>;
    using mixed_bounds = bounded_int<-1, 1.5>;
    using half_bounds = bounded_int<0.5, 1.5>;
    using empty_bounds = bounded_int<0.2, 0.8>;

    static_assert(std::is_same_v<double_bounds::basis_type, i8>);
    static_assert(sizeof(float_bounds) == 1);
    static_assert(sizeof(long_double_bounds) == 1);
    static_assert(sizeof(mixed_bounds) == 1);

    std::printf("VIOLATION: bounded_int with floating-point bounds compiles\n");

    // [0.5, 1.5] contains exactly one integer, 1. Expected if the bounds were honored: 0 1 0.
    std::printf("bounded_int<0.5, 1.5> accepts 0: %d, accepts 1: %d, accepts 2: %d\n",
                accepts<half_bounds>(std::int8_t {0}),
                accepts<half_bounds>(std::int8_t {1}),
                accepts<half_bounds>(std::int8_t {2}));

    // [0.2, 0.8] contains no integer. Expected if the bounds were honored: 0 0.
    std::printf("bounded_int<0.2, 0.8> accepts 0: %d, accepts 1: %d\n",
                accepts<empty_bounds>(std::int8_t {0}),
                accepts<empty_bounds>(std::int8_t {1}));

    return 1;
}

#elif MIN_CONTROL == 1

int main()
{
    const bounded_int<-1, 1> x {std::int8_t {0}};
    return static_cast<std::int8_t>(x) == 0 ? 0 : 2;
}

#elif MIN_CONTROL == 2

int main()
{
    const bounded_int<false, true> x {std::int8_t {0}};
    return 0;
}

#elif MIN_CONTROL == 3

int main()
{
    const bounded_uint<0.0, 1.0> x {std::uint8_t {0}};
    return 0;
}

#elif MIN_CONTROL == 4

int main()
{
    const bounded_int<0, 0> x {std::int8_t {0}};
    return 0;
}

#else
#error "unknown MIN_CONTROL"
#endif
