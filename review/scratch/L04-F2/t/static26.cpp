// H8: static-storage initializers whose trial constant evaluation hits an error.
// The program must build; the error then happens at runtime (exit, throw or handler).
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdlib>

using namespace boost::safe_numbers;

#if SN_CASE == 0
static strict_u8 g {strict_u8 {255} + strict_u8 {1}};          // runtime: std::exit(EXIT_FAILURE)
#elif SN_CASE == 1
static u8 g {u8 {255} + u8 {1}};                               // runtime: throws during static init
#elif SN_CASE == 2
static strict_i32 g {strict_i32 {1} / strict_i32 {0}};
#elif SN_CASE == 3
static sat_u8 g {sat_u8 {1} / sat_u8 {0}};
#elif SN_CASE == 4
static strict_u8 g {strict_add(u8 {255}, u8 {1})};
#elif SN_CASE == 5
static f64 g {f64 {1.0} / f64 {0.0}};
#elif SN_CASE == 6
static bounded_uint<0U, 100U> g {bounded_uint<0U, 100U> {60U} + bounded_uint<0U, 100U> {50U}};
#endif

int main()
{
    std::printf("main reached, g=%d\n", static_cast<int>(sizeof(g)));
    return 0;
}
