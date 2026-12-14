// Probe: floating-point bounds for bounded_int (D-12)
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdint>
#include <type_traits>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef CASE
#define CASE 0
#endif

int main()
{
#if CASE == 0
    using b = bounded_int<-1, 1>;
    const b x {std::int8_t {0}};
    std::printf("control %d\n", static_cast<int>(static_cast<std::int8_t>(x)));
#elif CASE == 1
    using b = bounded_int<-1.0, 1.0>;
    const b x {std::int8_t {0}};
    std::printf("double bounds compile; basis is i8: %d value %d\n", static_cast<int>(std::is_same_v<b::basis_type, i8>), static_cast<int>(static_cast<std::int8_t>(x)));
#elif CASE == 2
    using b = bounded_int<-1.0F, 1.0F>;
    const b x {std::int8_t {0}};
    std::printf("float bounds compile %d\n", static_cast<int>(static_cast<std::int8_t>(x)));
#elif CASE == 3
    using b = bounded_int<-1.0L, 1.0L>;
    const b x {std::int8_t {0}};
    std::printf("long double bounds compile %d\n", static_cast<int>(static_cast<std::int8_t>(x)));
#elif CASE == 4
    using b = bounded_int<0.5, 1.5>;
    const b x {std::int8_t {0}};
    std::printf("bounded_int<0.5, 1.5> holds %d\n", static_cast<int>(static_cast<std::int8_t>(x)));
    std::printf("limits min %d max %d\n", static_cast<int>(static_cast<std::int8_t>(std::numeric_limits<b>::min())), static_cast<int>(static_cast<std::int8_t>(std::numeric_limits<b>::max())));
    try
    {
        const b y {std::int8_t {2}};
        std::printf("2 accepted\n");
    }
    catch (const std::domain_error& e)
    {
        std::printf("2 rejected: %s\n", e.what());
    }
#elif CASE == 5
    using b = bounded_int<0.2, 0.8>;
    const b x {std::int8_t {0}};
    std::printf("bounded_int<0.2, 0.8> holds %d\n", static_cast<int>(static_cast<std::int8_t>(x)));
#elif CASE == 6
    using b = bounded_int<-0.5, 300.7>;
    const b x {std::int16_t {300}};
    std::printf("bounded_int<-0.5, 300.7> basis i16 %d holds %d\n", static_cast<int>(std::is_same_v<b::basis_type, i16>), static_cast<int>(static_cast<std::int16_t>(x)));
#elif CASE == 7
    using b = bounded_int<-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()>;
    std::printf("inf bounds compile, sizeof %zu\n", sizeof(b));
#elif CASE == 8
    using b = bounded_int<-1, 1.5>;
    const b x {std::int8_t {0}};
    std::printf("mixed int/double bounds compile\n");
#elif CASE == 9
    using b = bounded_int<'a', 'z'>;
    const b x {std::int8_t {'b'}};
    std::printf("char bounds compile\n");
#elif CASE == 10
    using b = bounded_uint<0.0, 1.0>;
    std::printf("bounded_uint double bounds compile\n");
#elif CASE == 11
    using b = bounded_int<false, true>;
    std::printf("bool bounds compile\n");
#elif CASE == 12
    using b = bounded_int<127.5, 128.5>;
    const b x {std::int16_t {128}};
    std::printf("bounded_int<127.5, 128.5> basis i16 %d\n", static_cast<int>(std::is_same_v<b::basis_type, i16>));
#elif CASE == 13
    using b = bounded_int<-1e30, 1e30>;
    std::printf("1e30 bounds compile, i128 %d\n", static_cast<int>(std::is_same_v<b::basis_type, i128>));
    const b x {boost::int128::int128 {5}};
#elif CASE == 14
    using b = bounded_int<-1e40, 1e40>;
    std::printf("1e40 bounds compile, i128 %d\n", static_cast<int>(std::is_same_v<b::basis_type, i128>));
    const b x {boost::int128::int128 {5}};
    std::printf("constructed\n");
#endif
    return 0;
}
