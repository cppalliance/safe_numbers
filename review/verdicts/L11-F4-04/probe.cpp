// Library-free probe: how each compiler reports a call to an 'error' attribute function
// that survives in a helper inlined into the user's function.
inline void check_divisor(unsigned d)
{
    if (__builtin_constant_p(d))
    {
        if (d == 0U)
        {
            void probe_fail() __attribute__((error("probe: division by zero")));
            probe_fail(); // line 10: the helper's line
        }
    }
}

inline unsigned safe_div(unsigned a, unsigned d)
{
    check_divisor(d);
    if (d == 0U)
    {
        throw 1;
    }
    return a / d;
}

#ifndef SN_TRY
unsigned user() { return safe_div(10U, 0U); } // line 26: the user's line
#else
unsigned user()
{
    try
    {
        return safe_div(10U, 0U); // line 32: the user's line
    }
    catch (...)
    {
        return 0U;
    }
}
#endif

int main()
{
    return 0;
}
