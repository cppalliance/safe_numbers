// L01-F1-06 validator scope probe. Prints a table; exit code is the number of rows where a failed
// parse changed the output argument (capped at 100). Not a pass/fail reproducer.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

auto ec_name(const std::errc ec) -> const char*
{
    return ec == std::errc {} ? "ok" :
           ec == std::errc::invalid_argument ? "invalid_argument" :
           ec == std::errc::result_out_of_range ? "result_out_of_range" : "other";
}

auto fmt_name(const chars_format fmt) -> const char*
{
    return fmt == chars_format::general ? "general" :
           fmt == chars_format::scientific ? "scientific" :
           fmt == chars_format::fixed ? "fixed" : "hex";
}

// Parses text into T {1.5} and into a plain B {1.5}; reports both.
template <class T, class B>
auto row(const char* name, const char* text, const chars_format fmt) -> int
{
    const auto last {text + std::strlen(text)};
    B plain {static_cast<B>(1.5)};
    const auto pr {boost::charconv::from_chars(text, last, plain, fmt)};

    T value {static_cast<B>(1.5)};
    auto threw {false};
    boost::charconv::from_chars_result r {text, std::errc {}};
    try
    {
        r = boost::charconv::from_chars(text, last, value, fmt);
    }
    catch (const std::exception& e)
    {
        threw = true;
        std::printf("%-26s %-10s %-10s THROWS %s\n", name, fmt_name(fmt), text, e.what());
        return 1;
    }

    const auto after {static_cast<B>(value)};
    const auto changed {r.ec != std::errc {} && after != static_cast<B>(1.5)};
    std::printf("%-26s %-10s %-10s ec=%-19s ptr=+%d after=%-5g | plain: ec=%-19s ptr=+%d after=%g%s\n",
                name, fmt_name(fmt), text, ec_name(r.ec), static_cast<int>(r.ptr - text), static_cast<double>(after),
                ec_name(pr.ec), static_cast<int>(pr.ptr - text), static_cast<double>(plain),
                changed ? "  <-- CHANGED" : "");
    static_cast<void>(threw);
    return changed ? 1 : 0;
}

int main()
{
    auto n {0};

    // f64, every format, both error kinds.
    n += row<f64, double>("f64", "xyz", chars_format::general);
    n += row<f64, double>("f64", "xyz", chars_format::scientific);
    n += row<f64, double>("f64", "xyz", chars_format::fixed);
    n += row<f64, double>("f64", "xyz", chars_format::hex);
    n += row<f64, double>("f64", "+1.0", chars_format::general);
    n += row<f64, double>("f64", " 1.0", chars_format::general);
    n += row<f64, double>("f64", "1e5", chars_format::fixed);
    n += row<f64, double>("f64", "1.5", chars_format::scientific);
    n += row<f64, double>("f64", "1e400", chars_format::general);
    n += row<f64, double>("f64", "1e400", chars_format::scientific);
    n += row<f64, double>("f64", "-1e400", chars_format::general);
    n += row<f64, double>("f64", "1e-400", chars_format::general);
    n += row<f64, double>("f64", "-1e-400", chars_format::general);
    n += row<f64, double>("f64", "1p5000", chars_format::hex);

    // Other targets.
    n += row<f32, float>("f32", "xyz", chars_format::general);
    n += row<f32, float>("f32", "1e39", chars_format::general);
    n += row<f32, float>("f32", "1e-50", chars_format::general);
    n += row<sat_f32, float>("sat_f32", "xyz", chars_format::general);
    n += row<sat_f32, float>("sat_f32", "1e39", chars_format::general);
    n += row<sat_f64, double>("sat_f64", "xyz", chars_format::general);
    n += row<sat_f64, double>("sat_f64", "1e400", chars_format::general);
    n += row<bounded_float<-1.0, 2.0>, double>("bounded_float<-1.0, 2.0>", "xyz", chars_format::general);
    n += row<bounded_float<-1.0, 2.0>, double>("bounded_float<-1.0, 2.0>", "1e400", chars_format::general);
    n += row<bounded_float<-1.0F, 2.0F>, float>("bounded_float<-1.0F, 2.0F>", "xyz", chars_format::general);

    // Outside the finding (C.CHARCONV.FROM.4): 0.0 is not in the domain, so the same assignment throws.
    n += row<bounded_float<1.0, 2.0>, double>("bounded_float<1.0, 2.0>", "xyz", chars_format::general);

    // Successful parses as a sanity row: the value must change to the parsed number.
    n += row<f64, double>("f64", "2.25", chars_format::general);
    n += row<f64, double>("f64", "2.25abc", chars_format::general);

    // What the erange variant of Boost.Charconv stores (the Q-06 residual reading).
    for (const auto* text : {"1e400", "-1e400", "1e-400", "-1e-400"})
    {
        auto d {1.5};
        const auto r {boost::charconv::from_chars_erange(text, text + std::strlen(text), d)};
        std::printf("from_chars_erange(double)  %-10s ec=%-19s after=%g signbit=%d\n",
                    text, ec_name(r.ec), d, static_cast<int>(std::signbit(d)));

        f64 v {1.5};
        const auto wr {boost::charconv::from_chars(text, text + std::strlen(text), v)};
        const auto w {static_cast<double>(v)};
        std::printf("wrapper (f64)              %-10s ec=%-19s after=%g signbit=%d\n",
                    text, ec_name(wr.ec), w, static_cast<int>(std::signbit(w)));
    }

    std::printf("rows where a failed parse changed the output: %d\n", n);
    return n > 100 ? 100 : n;
}
