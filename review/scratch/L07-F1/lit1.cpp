// Float literal probes (C.CONV.LIT.4): double rounding through long double, and the range check.
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/literals.hpp>
#include <cfloat>
#include <cstdio>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

template <class Fn>
void show(const char* text, Fn fn, const double builtin)
{
    try
    {
        const auto v {fn()};
        const double d {static_cast<double>(static_cast<typename decltype(v)::basis_type>(v))};
        std::printf("%-48s -> %a   builtin literal %a   %s\n", text, d, builtin, d == builtin ? "same" : "DIFFERENT");
    }
    catch (const std::exception& e)
    {
        std::printf("%-48s threw \"%s\"   builtin literal %a\n", text, e.what(), builtin);
    }
}

int main()
{
    std::printf("LDBL_MANT_DIG=%d\n", LDBL_MANT_DIG);
    show("1.00000005960464477539062500000000001_f32", [] { return 1.00000005960464477539062500000000001_f32; }, 1.00000005960464477539062500000000001f);
    show("0.50000002980232238769531250000000001_f32", [] { return 0.50000002980232238769531250000000001_f32; }, 0.50000002980232238769531250000000001f);
    show("16777217.000000001_f32", [] { return 16777217.000000001_f32; }, 16777217.000000001f);
    show("3.4028235e38_f32 (shortest text of FLT_MAX)", [] { return 3.4028235e38_f32; }, 3.4028235e38f);
    show("3.40282347e+38_f32 (the FLT_MAX macro text)", [] { return 3.40282347e+38_f32; }, 3.40282347e+38f);
    show("3.4028234e38_f32", [] { return 3.4028234e38_f32; }, 3.4028234e38f);
    show("1e-46_f32", [] { return 1e-46_f32; }, 1e-46f);
    show("0x1p-149_f32", [] { return 0x1p-149_f32; }, 0x1p-149f);
    show("0.1_f32", [] { return 0.1_f32; }, 0.1f);
    show("1.7976931348623157e308_f64", [] { return 1.7976931348623157e308_f64; }, 1.7976931348623157e308);
    show("1.7976931348623158e308_f64", [] { return 1.7976931348623158e308_f64; }, 1.7976931348623158e308);
    show("4.9e-324_f64", [] { return 4.9e-324_f64; }, 4.9e-324);
    show("1e-400_f64", [] { return 1e-400_f64; }, 0.0);
    return 0;
}
