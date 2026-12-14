// L11-F4-01: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT on Clang, a constant MIN / -1 or
// MIN % -1 is never diagnosed, although the sibling zero-divisor check of the same helper is.
//
// SN_FORM 0 is the control: a constant zero divisor, which the config must reject for the
// comparison to mean anything. SN_FORM 1 and up are the forms of C.CA.DIAG.1 (b); each must be a
// build error. If one builds, the program runs it and reports the runtime error it ends in.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef SN_FORM
#  error "define SN_FORM"
#endif

#if SN_FORM == 0
#  define SN_TEXT "i32{10} / i32{0}"
[[gnu::noinline]] i32 operation() { return i32 {10} / i32 {0}; }
#elif SN_FORM == 1
// compile_time_checks.adoc:69, the page's own example
#  define SN_TEXT "i32{INT32_MIN} / i32{-1}"
[[gnu::noinline]] i32 operation() { return i32{INT32_MIN} / i32{-1}; }
#elif SN_FORM == 2
#  define SN_TEXT "i32{INT32_MIN} % i32{-1}"
[[gnu::noinline]] i32 operation() { return i32 {INT32_MIN} % i32 {-1}; }
#elif SN_FORM == 3
#  define SN_TEXT "i8{INT8_MIN} / i8{-1}"
[[gnu::noinline]] i8 operation() { return i8 {std::numeric_limits<std::int8_t>::min()} / i8 {static_cast<std::int8_t>(-1)}; }
#elif SN_FORM == 4
#  define SN_TEXT "i16{INT16_MIN} % i16{-1}"
[[gnu::noinline]] i16 operation() { return i16 {std::numeric_limits<std::int16_t>::min()} % i16 {static_cast<std::int16_t>(-1)}; }
#elif SN_FORM == 5
#  define SN_TEXT "i64{INT64_MIN} / i64{-1}"
[[gnu::noinline]] i64 operation() { return i64 {std::numeric_limits<std::int64_t>::min()} / i64 {std::int64_t {-1}}; }
#elif SN_FORM == 6
#  define SN_TEXT "i32 v{INT32_MIN}; v /= i32{-1}"
[[gnu::noinline]] i32 operation() { i32 v {INT32_MIN}; v /= i32 {-1}; return v; }
#elif SN_FORM == 7
// the whole call chain is inlined into this function, so no call depth is left
#  define SN_TEXT "i32{INT32_MIN} / i32{-1} in a [[gnu::flatten]] function"
[[gnu::noinline]] [[gnu::flatten]] i32 operation() { return i32 {INT32_MIN} / i32 {-1}; }
#elif SN_FORM == 8
#  define SN_TEXT "div<overflow_policy::throw_exception>(i32{INT32_MIN}, i32{-1})"
[[gnu::noinline]] i32 operation() { return div<overflow_policy::throw_exception>(i32 {INT32_MIN}, i32 {-1}); }
#else
#  error "unknown SN_FORM"
#endif

int main()
{
    try
    {
        static_cast<void>(operation());
    }
    catch (const std::overflow_error& e)
    {
        std::printf("VIOLATION: %s built with the compile-time checks on; at runtime it throws std::overflow_error \"%s\"\n", SN_TEXT, e.what());
        return 1;
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: %s built with the compile-time checks on; at runtime it throws \"%s\"\n", SN_TEXT, e.what());
        return 1;
    }

    std::printf("VIOLATION: %s built with the compile-time checks on and returned\n", SN_TEXT);
    return 1;
}
