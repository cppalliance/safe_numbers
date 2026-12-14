// L11-F4-04 minimized. Not run: check.sh builds it with the macro and reads the build output.
// Three divisions, one with a constant zero divisor on line 9 (plain) or line 17 (SN_TRY).
#include <boost/safe_numbers.hpp>

using namespace boost::safe_numbers;

#ifndef SN_TRY
u32 first()  { return u32{10U} / u32{5U}; }
u32 second() { return u32{10U} / u32{0U}; } // line 9: the violation
u32 third()  { return u32{10U} / u32{2U}; }
#else
u32 first()  { return u32{10U} / u32{5U}; }
u32 second()
{
    try
    {
        return u32{10U} / u32{0U}; // line 17: the violation
    }
    catch (...)
    {
        return u32{0U};
    }
}
u32 third()  { return u32{10U} / u32{2U}; }
#endif

int main()
{
    return 0;
}
