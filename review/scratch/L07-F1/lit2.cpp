// _f64 through an 80-bit long double (x86): short tokens that round twice.
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/literals.hpp>
#include <cfloat>
#include <cstdio>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
#define SHOW(TOK) do { const double lit {static_cast<double>(TOK##_f64)}; const double bare {TOK}; \
    std::printf("%-10s _f64 -> %a   double literal %a   %s\n", #TOK, lit, bare, lit == bare ? "same" : "DIFFERENT"); if (lit != bare) { ++diff; } } while (0)
int main()
{
    int diff {0};
    std::printf("LDBL_MANT_DIG=%d\n", LDBL_MANT_DIG);
    SHOW(0.939637); SHOW(0.374889); SHOW(0.575988); SHOW(0.580262); SHOW(0.484486); SHOW(0.152878); SHOW(0.459869); SHOW(0.242243);
    SHOW(0.1); SHOW(2.718281828459045);
    static_assert(static_cast<double>(0.1_f64) == 0.1);
    std::printf("%d of 10 differ\n", diff);
    return diff == 0 ? 0 : 1;
}
