// gcd / lcm with an operand equal to MIN where the exact result IS representable.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include "oracle/constexpr_probe.hpp"
#include <cstdio>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

template <class T>
constexpr auto mn() -> T { return T {std::numeric_limits<typename T::basis_type>::min()}; }
template <class T>
constexpr auto k(const int v) -> T { return T {static_cast<typename T::basis_type>(v)}; }
template <class T>
auto rmn() -> T { return T {sn::opaque(std::numeric_limits<typename T::basis_type>::min())}; }
template <class T>
auto rk(const int v) -> T { return T {sn::opaque(static_cast<typename T::basis_type>(v))}; }

#define ROW(T)                                                                                                                   \
    std::printf("%-5s gcd(MIN,6): constant %d  gcd(6,MIN): constant %d  lcm(MIN,0): constant %d  lcm(0,MIN): constant %d  gcd(MIN+1,6): constant %d\n", #T, \
                static_cast<int>(SN_IS_CONSTANT(gcd(mn<T>(), k<T>(6)))), static_cast<int>(SN_IS_CONSTANT(gcd(k<T>(6), mn<T>()))),   \
                static_cast<int>(SN_IS_CONSTANT(lcm(mn<T>(), k<T>(0)))), static_cast<int>(SN_IS_CONSTANT(lcm(k<T>(0), mn<T>()))),   \
                static_cast<int>(SN_IS_CONSTANT(gcd(mn<T>() + k<T>(1), k<T>(6)))));

#define RUN(T)                                                                                                    \
    std::printf("%-5s runtime gcd(MIN,6) == 2: %d\n", #T, static_cast<int>(gcd(rmn<T>(), rk<T>(6)) == k<T>(2))); std::fflush(stdout); \
    std::printf("%-5s runtime gcd(6,MIN) == 2: %d\n", #T, static_cast<int>(gcd(rk<T>(6), rmn<T>()) == k<T>(2))); std::fflush(stdout); \
    std::printf("%-5s runtime lcm(MIN,0) == 0: %d\n", #T, static_cast<int>(lcm(rmn<T>(), rk<T>(0)) == k<T>(0))); std::fflush(stdout); \
    std::printf("%-5s runtime lcm(0,MIN) == 0: %d\n", #T, static_cast<int>(lcm(rk<T>(0), rmn<T>()) == k<T>(0))); std::fflush(stdout);

int main(int argc, char** argv)
{
    ROW(i8) ROW(i16) ROW(i32) ROW(i64) ROW(i128) ROW(sat_i32) ROW(strict_i64)
    std::fflush(stdout);
    const int which {argc > 1 ? argv[1][0] - '0' : 9};
    if (which == 0 || which == 9) { RUN(i8) }
    if (which == 1 || which == 9) { RUN(i16) }
    if (which == 2 || which == 9) { RUN(i128) }
    if (which == 3 || which == 9) { RUN(i32) }
    if (which == 4 || which == 9) { RUN(i64) }
    return 0;
}
