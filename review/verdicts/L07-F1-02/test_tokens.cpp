// L07-F1-02 validator: do the tokens used by the library's own literal tests separate the two readings?
// Prints 1 per token when X_f32 == f32{Xf} or X_f64 == f64{X}. Returns 1 if any token separates them.

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/literals.hpp>
#include <cfloat>
#include <cstdio>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

static int separated {0};

static void report(const char* what, const bool same)
{
    std::printf("%-28s %d\n", what, static_cast<int>(same));
    if (!same)
    {
        ++separated;
    }
}

int main()
{
    std::printf("LDBL_MANT_DIG = %d\n", LDBL_MANT_DIG);
    report("1.5_f32", 1.5_f32 == f32 {1.5f});
    report("0.0_f32", 0.0_f32 == f32 {0.0f});
    report("1.0e10_f32", 1.0e10_f32 == f32 {1.0e10f});
    report("1.0e-30_f32", 1.0e-30_f32 == f32 {1.0e-30f});
    report("3.0e38_f32", 3.0e38_f32 == f32 {3.0e38f});
    report("3.14_f32", 3.14_f32 == f32 {3.14f});
    report("1.5_f64", 1.5_f64 == f64 {1.5});
    report("0.0_f64", 0.0_f64 == f64 {0.0});
    report("1.0e100_f64", 1.0e100_f64 == f64 {1.0e100});
    report("1.0e-300_f64", 1.0e-300_f64 == f64 {1.0e-300});
    report("1.0e308_f64", 1.0e308_f64 == f64 {1.0e308});
    report("2.718281828459045_f64", 2.718281828459045_f64 == f64 {2.718281828459045});
    return separated == 0 ? 0 : 1;
}
