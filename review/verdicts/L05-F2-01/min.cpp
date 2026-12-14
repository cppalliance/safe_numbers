// L05-F2-01 minimized: no harness headers. Build with -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT.
// Both operands come from argc, so neither is a compile-time constant.
// Run with no arguments (argc == 1): den is 0 and the documented std::domain_error must be
// thrown and caught. Expected: the TU builds, prints "ok" and returns 0.
// Violation: the build stops with "signed division by zero" (GCC) or an undefined
// _compile_assert_fail_NN symbol (Clang).

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

int main(int argc, char**)
{
    const i32 num {static_cast<std::int32_t>(argc + 99)};
    const i32 den {static_cast<std::int32_t>(argc - 1)};

    if (den == i32 {0})
    {
        try
        {
            static_cast<void>(num / den);
        }
        catch (const std::domain_error&)
        {
            std::puts("ok: std::domain_error thrown and caught");
            return 0;
        }

        std::puts("VIOLATION: no exception from a zero divisor");
        return 1;
    }

    std::puts("run with no arguments");
    return 2;
}
