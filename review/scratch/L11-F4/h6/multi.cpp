// The page's four examples, each in a translation unit that also uses the same operator on
// runtime values SN_USES times (as any real program does).
#include <boost/safe_numbers.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

#ifndef SN_USES
#define SN_USES 1
#endif

#if SN_OP == 1
using T = u32;
#define OP /
T bad() { return u32{10} / u32{0}; }
#elif SN_OP == 2
using T = u8;
#define OP +
T bad() { return u8{200} + u8{100}; }
#elif SN_OP == 3
using T = u32;
#define OP <<
T bad() { return u32{1} << u32{40}; }
#elif SN_OP == 4
using T = i32;
#define OP /
T bad() { return i32{INT32_MIN} / i32{-1}; }
#elif SN_OP == 5
using T = u32;
#define OP -
T bad() { return u32{1} - u32{2}; }
#elif SN_OP == 6
using T = u32;
#define OP *
T bad() { return u32{65536} * u32{65536}; }
#elif SN_OP == 7
using T = i32;
#define OP +
T bad() { return i32{INT32_MAX} + i32{1}; }
#elif SN_OP == 8
using T = i32;
#define OP %
T bad() { return i32{10} % i32{0}; }
#endif

#if SN_USES >= 1
T use1(T a, T b) { return a OP b; }
#endif
#if SN_USES >= 2
T use2(T a, T b, T c) { return (a OP b) OP c; }
#endif
#if SN_USES >= 3
T use3(T a, T b, T c, T d) { return (a OP b) OP (c OP d); }
T use4(T a, T b) { return b OP a; }
T use5(T a, T b, T c) { return a OP (b OP c); }
#endif

int main() { return 0; }
