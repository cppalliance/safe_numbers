// L11-F4-02 minimized: two tests of the documented exception in main, each with a literal
// zero divisor in the statement itself.
//
// Build: g++ -std=c++20 -O2 -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
// Expected (compile_time_checks.adoc:89 and :96-97): a build error, "unsigned division by zero".
// If the TU builds, the contract is violated: it prints VIOLATION and returns 1.
// -DMIN_ONE keeps only the first test. That is the control and it must be rejected.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

int main()
{
    int caught {0};

    try
    {
        static_cast<void>(u32{10U} / u32{0U});
    }
    catch (const std::domain_error&)
    {
        ++caught;
    }

#ifndef MIN_ONE
    try
    {
        static_cast<void>(u32{20U} / u32{0U});
    }
    catch (const std::domain_error&)
    {
        ++caught;
    }
#endif

    std::printf("VIOLATION: built with the macro defined; %d constant zero divisor(s) threw at runtime\n", caught);
    return 1;
}
