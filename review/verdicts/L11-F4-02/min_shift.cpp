// L11-F4-02, second minimized form: three tests of the documented exception in main, each a
// shift of a literal by a literal count past the width of u32. This form is also accepted by
// GCC 13, 14 and 15 on Linux, where the two divisions of min.cpp are rejected.
//
// Build: g++ -std=c++20 -O2 -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
// Expected (compile_time_checks.adoc:68 and :89): a build error, "unsigned left shift past type width".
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
        static_cast<void>(u32{1U} << u32{40U});
    }
    catch (const std::overflow_error&)
    {
        ++caught;
    }

#ifndef MIN_ONE
    try
    {
        static_cast<void>(u32{1U} << u32{32U});
    }
    catch (const std::overflow_error&)
    {
        ++caught;
    }

    try
    {
        static_cast<void>(u32{2U} << u32{50U});
    }
    catch (const std::overflow_error&)
    {
        ++caught;
    }
#endif

    std::printf("VIOLATION: built with the macro defined; %d constant shift(s) past the width threw at runtime\n", caught);
    return 1;
}
