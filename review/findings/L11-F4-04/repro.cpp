// L11-F4-04: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT on Clang, the diagnostic of a caught
// violation does not say where the violation is: the compile error names a line of the library
// only, and the link error names neither a line nor the violated precondition.
//
// This file is not run. run.sh compiles it with the macro defined and reads the compiler output.
// SN_SHAPE 1: the page's first example in a plain function (compile-error mode on Clang).
// SN_SHAPE 2: the same expression inside a try block (link-error mode on Clang).
// The violations sit on the lines marked HERE; run.sh looks for those line numbers.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>

using namespace boost::safe_numbers;

#if SN_SHAPE == 1

u32 shares_per_holder()
{
    return u32{10} / u32{0}; // HERE
}

int main()
{
    std::printf("%u\n", static_cast<std::uint32_t>(shares_per_holder()));
    return 0;
}

#elif SN_SHAPE == 2

u32 shares_per_holder_or_zero()
{
    try
    {
        return u32{10} / u32{0}; // HERE
    }
    catch (const std::exception&)
    {
        return u32 {0U};
    }
}

int main()
{
    std::printf("%u\n", static_cast<std::uint32_t>(shares_per_holder_or_zero()));
    return 0;
}

#else
#  error "define SN_SHAPE as 1 or 2"
#endif
