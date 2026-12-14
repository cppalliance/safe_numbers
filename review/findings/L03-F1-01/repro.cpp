// L03-F1-01: the _u128 and _i128 literals return a value that is not the value of the token.
//
// C.CONV.LIT.3: a token that is not a plain digit string must either return its language
// value or throw std::invalid_argument; it must not return another value.
//
// Each row is checked three ways: the literal expression at runtime, a direct call of the
// literal operator with an opaque pointer (no constant folding), and constant evaluation.

#include <boost/safe_numbers/literals.hpp>
#include "oracle/adapt.hpp"
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
namespace so = sn::oracle;

namespace
{

int violations {0};

struct outcome
{
    bool threw_invalid {false};
    bool threw_other {false};
    std::string text {};
    so::big value {};
};

template <class F>
auto observe(F f) -> outcome
{
    outcome o {};
    try
    {
        o.value = so::to_z(f());
        o.text = o.value.str();
    }
    catch (const std::invalid_argument& e)
    {
        o.threw_invalid = true;
        o.text = std::string {"std::invalid_argument: "} + e.what();
    }
    catch (const std::exception& e)
    {
        o.threw_other = true;
        o.text = std::string {"other exception: "} + e.what();
    }
    return o;
}

// language_value is empty when the token has no integer value (1.5, .5)
void judge(const char* token, const char* suffix, const char* how, const outcome& o, const std::string& language_value)
{
    const bool ok {o.threw_invalid || (!o.threw_other && !language_value.empty() && o.value == so::big {language_value})};
    if (!ok)
    {
        ++violations;
        std::printf("VIOLATION: %s%s (%s) gives %s; language value of the token: %s; allowed: that value or std::invalid_argument\n",
                    token, suffix, how, o.text.c_str(), language_value.empty() ? "not an integer" : language_value.c_str());
    }
}

// The literal was accepted as a constant expression with a value other than the language value
void report_constant(const char* token, const char* suffix, const std::string& language_value)
{
    ++violations;
    if (language_value.empty())
    {
        std::printf("VIOLATION: %s%s is accepted as a constant expression although the token has no integer value\n",
                    token, suffix);
    }
    else
    {
        std::printf("VIOLATION: %s%s is a constant expression whose value is not %s\n", token, suffix, language_value.c_str());
    }
}

// Constant evaluation: fails to be a constant expression unless the literal equals expected
template <class T>
constexpr auto same_or_throw(const T value, const unsigned long long expected) -> int
{
    using basis = typename T::basis_type;
    if (value != T {basis {expected}})
    {
        throw 1;
    }
    return 0;
}

} // namespace

// TOKEN is pasted to the suffix, so the compiler sees the real literal.
#define SN_ROW(TOKEN, LANG, LANG_ULL) \
    do \
    { \
        judge(#TOKEN, "_u128", "literal, runtime", observe([] { return TOKEN##_u128; }), LANG); \
        judge(#TOKEN, "_i128", "literal, runtime", observe([] { return TOKEN##_i128; }), LANG); \
        judge(#TOKEN, "_u128", "operator call, opaque pointer", \
              observe([] { return operator""_u128(sn::opaque(static_cast<const char*>(#TOKEN))); }), LANG); \
        judge(#TOKEN, "_i128", "operator call, opaque pointer", \
              observe([] { return operator""_i128(sn::opaque(static_cast<const char*>(#TOKEN))); }), LANG); \
        if (SN_IS_CONSTANT(TOKEN##_u128) && !SN_IS_CONSTANT(same_or_throw(TOKEN##_u128, LANG_ULL))) \
        { \
            report_constant(#TOKEN, "_u128", LANG); \
        } \
        if (SN_IS_CONSTANT(TOKEN##_i128) && !SN_IS_CONSTANT(same_or_throw(TOKEN##_i128, LANG_ULL))) \
        { \
            report_constant(#TOKEN, "_i128", LANG); \
        } \
    } while (false)

int main()
{
    // Controls: plain decimal digit strings
    SN_ROW(255, "255", 255ULL);
    SN_ROW(1000, "1000", 1000ULL);

    // Hexadecimal and binary prefixes
    SN_ROW(0xFF, "255", 255ULL);
    SN_ROW(0XFF, "255", 255ULL);
    SN_ROW(0b101, "5", 5ULL);

    // Digit separators
    SN_ROW(1'000, "1000", 1000ULL);
    SN_ROW(1'000'000, "1000000", 1000000ULL);

    // Floating-form tokens: a raw literal operator receives them too.
    // 1e3 has the integer value 1000; 1.5 and .5 have no integer value.
    // For 1.5 and .5 the last argument is a value the result cannot have, so the row is
    // reported whenever the literal is accepted as a constant expression at all.
    SN_ROW(1e3, "1000", 1000ULL);
    SN_ROW(1.5, "", 0xFFFFFFFFFFFFFFFFULL);
    SN_ROW(.5, "", 0xFFFFFFFFFFFFFFFFULL);

    if (violations != 0)
    {
        std::printf("%d violations\n", violations);
        return 1;
    }

    std::printf("ok\n");
    return 0;
}
