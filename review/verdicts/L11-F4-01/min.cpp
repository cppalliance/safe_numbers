// L11-F4-01 validator minimization. No harness headers.
//
// Build with -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT at -O1 or higher.
//   -DMIN_FORM=0  control: constant zero divisor. Must be a build error, else the config proves nothing.
//   -DMIN_FORM=1  compile_time_checks.adoc:69: i32{INT32_MIN} / i32{-1}. Contract: build error.
//   -DMIN_FORM=2  i32{INT32_MIN} % i32{-1}. Contract: build error.
//
// INT32_MIN / -1 is 2147483648, one above INT32_MAX (2147483647), so both operands are
// constants of the C.CA.DIAG.1 (b) set. If the TU builds, the program prints what happened.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef MIN_FORM
#  define MIN_FORM 1
#endif

#if MIN_FORM == 0
i32 bad()
{
    return i32{10} / i32{0};
}
#elif MIN_FORM == 1
i32 bad()
{
    return i32{INT32_MIN} / i32{-1};
}
#elif MIN_FORM == 2
i32 bad()
{
    return i32{INT32_MIN} % i32{-1};
}
#else
#  error "unknown MIN_FORM"
#endif

int main()
{
    try
    {
        static_cast<void>(bad());
    }
    catch (const std::overflow_error& e)
    {
        std::printf("VIOLATION: form %d built with the checks on; runtime std::overflow_error \"%s\"\n", MIN_FORM, e.what());
        return 1;
    }
    catch (const std::domain_error& e)
    {
        std::printf("form %d built with the checks on; runtime std::domain_error \"%s\"\n", MIN_FORM, e.what());
        return 1;
    }

    std::printf("VIOLATION: form %d built with the checks on and returned a value\n", MIN_FORM);
    return 1;
}
