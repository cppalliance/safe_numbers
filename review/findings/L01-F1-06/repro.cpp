// L01-F1-06: a failed floating-point from_chars overwrites the output argument with 0.0 instead
// of leaving it unmodified as std::from_chars does (C.CHARCONV.FROM.3, answered Q-06; the float
// overloads are named by that clause). Same pattern as HX-02 in the second overload.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstring>
#include <system_error>

using namespace boost::safe_numbers;

auto name_of(const std::errc ec) -> const char*
{
    return ec == std::errc {} ? "no error" :
           ec == std::errc::invalid_argument ? "invalid_argument" :
           ec == std::errc::result_out_of_range ? "result_out_of_range" : "another error";
}

// Parses text into a T preset to sentinel. B is the underlying float type.
// The same text is parsed into a plain B with Boost.Charconv as the reference.
template <class T, class B>
auto check(const char* name, const char* text, const std::errc want_ec, const B sentinel) -> int
{
    T value {sentinel};
    const auto r {boost::charconv::from_chars(text, text + std::strlen(text), value)};

    B plain {sentinel};
    const auto pr {boost::charconv::from_chars(text, text + std::strlen(text), plain)};

    if (r.ec != want_ec || pr.ec != want_ec)
    {
        std::printf("unexpected ec for %s \"%s\" (%s, plain %s); not the property under test\n",
                    name, text, name_of(r.ec), name_of(pr.ec));
        return 0;
    }

    const auto after {static_cast<B>(value)};

    if (after != sentinel)
    {
        std::printf("VIOLATION: from_chars(\"%s\") into %s failed with %s but changed the output from %g to %g "
                    "(plain %s holds %g after the same call)\n",
                    text, name, name_of(r.ec), static_cast<double>(sentinel), static_cast<double>(after),
                    sizeof(B) == sizeof(float) ? "float" : "double", static_cast<double>(plain));
        return 1;
    }

    std::printf("ok: \"%s\" left the %s output unmodified\n", text, name);
    return 0;
}

int main()
{
    auto bad {0};

    bad |= check<f64, double>("f64", "xyz", std::errc::invalid_argument, 1.5);
    bad |= check<f64, double>("f64", "", std::errc::invalid_argument, 1.5);
    bad |= check<f64, double>("f64", "1e400", std::errc::result_out_of_range, 1.5);
    bad |= check<f64, double>("f64", "-1e400", std::errc::result_out_of_range, 1.5);
    bad |= check<f64, double>("f64", "1e-400", std::errc::result_out_of_range, 1.5);
    bad |= check<f32, float>("f32", "xyz", std::errc::invalid_argument, 1.5F);
    bad |= check<f32, float>("f32", "1e39", std::errc::result_out_of_range, 1.5F);
    bad |= check<f32, float>("f32", "1e-50", std::errc::result_out_of_range, 1.5F);
    bad |= check<sat_f64, double>("sat_f64", "xyz", std::errc::invalid_argument, 1.5);
    bad |= check<bounded_float<-1.0, 2.0>, double>("bounded_float<-1.0, 2.0>", "xyz", std::errc::invalid_argument, 1.5);

    return bad;
}
