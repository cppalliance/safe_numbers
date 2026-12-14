// L02-F2-02: std::format of u128 / i128 rejects the documented locale modifier L
// (and a dynamic width) with std::format_error; u64 / i64 format the same specs.
//
// The reference is std::vformat of the same spec on a builtin integer with the same value
// (C.FMT.STD.1). The classic "C" locale is in effect, so L adds no separators.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdio>
#include <exception>
#include <format>
#include <string>

using namespace boost::safe_numbers;

struct outcome
{
    bool threw {false};
    std::string exception_type {};
    std::string text {};
};

template <class T>
outcome run(const char* spec, const T& value, const int width)
{
    outcome r {};
    try
    {
        r.text = std::vformat(spec, std::make_format_args(value, width));
    }
    catch (const std::format_error& e)
    {
        r.threw = true;
        r.exception_type = "std::format_error ";
        r.text = e.what();
    }
    catch (const std::exception& e)
    {
        r.threw = true;
        r.exception_type = "another exception ";
        r.text = e.what();
    }
    return r;
}

static int violations {0};

template <class Safe, class Builtin>
void compare(const char* type_name, const char* spec, const Safe& safe_value, const Builtin& builtin_value)
{
    const int width {12};
    const auto want {run(spec, builtin_value, width)};
    const auto got {run(spec, safe_value, width)};
    if (want.threw == got.threw && (want.threw || want.text == got.text))
    {
        return;
    }
    ++violations;
    std::printf("VIOLATION: std::vformat(\"%s\", %s): expected %s\"%s\"; observed %s\"%s\"\n", spec, type_name,
                want.exception_type.c_str(), want.text.c_str(), got.exception_type.c_str(), got.text.c_str());
}

int main()
{
    const unsigned long long ub {1234567ULL};
    const long long sb {-1234567LL};
    const u64 a64 {ub};
    const i64 s64 {sb};
    const u128 a128 {boost::int128::uint128 {ub}};
    const i128 s128 {boost::int128::int128 {sb}};

    // The second argument (12) is used only by the specs with a nested width field.
    for (const char* spec : {"{}", "{:x}", "{:>12}", "{:+}", "{:L}", "{:Ld}", "{:12L}", "{:#Lx}", "{:{}}", "{0:>{1}}"})
    {
        compare("u64", spec, a64, ub);
        compare("i64", spec, s64, sb);
        compare("u128", spec, a128, ub);
        compare("i128", spec, s128, sb);
    }

    if (violations == 0)
    {
        std::printf("u128 and i128 format every spec like the builtin integer of the same value\n");
        return 0;
    }
    return 1;
}
