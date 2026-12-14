// Validator side probe: floating bounds beyond the integer ranges. Not part of the verdict's min.cpp.
#include <boost/safe_numbers/bounded_integers.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace boost::safe_numbers;

int main()
{
#if PROBE == 1
    using b = bounded_int<-1e300, 1e300>;
    std::printf("bounded_int<-1e300, 1e300> compiles; basis is i128: %d\n", static_cast<int>(std::is_same_v<b::basis_type, i128>));
    const b x {std::int64_t {0}};
#elif PROBE == 2
    using b = bounded_int<0.0, std::numeric_limits<double>::infinity()>;
    std::printf("bounded_int<0.0, inf> compiles; basis is i128: %d\n", static_cast<int>(std::is_same_v<b::basis_type, i128>));
    const b x {std::int64_t {0}};
#elif PROBE == 3
    using b = bounded_int<-0.5, 0.5>;
    const b x {std::int8_t {0}};
    std::printf("bounded_int<-0.5, 0.5> compiles, holds %d\n", static_cast<int>(static_cast<std::int8_t>(x)));
#elif PROBE == 4
    using b = bounded_int<0.0, 1e10>;
    std::printf("bounded_int<0.0, 1e10> compiles; basis is i64: %d\n", static_cast<int>(std::is_same_v<b::basis_type, i64>));
#endif
    return 0;
}
