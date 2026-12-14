// Probe: stream round trips (floats at default precision, negative signed in hex/oct), float format sanity
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <boost/safe_numbers/format.hpp>
#include <format>
#include <sstream>
#include <iomanip>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

template <class T, class B, class M>
void rt(const char* tn, B raw, M manip, const char* mn)
{
    std::stringstream ss;
    manip(ss);
    const T x {raw};
    ss << x;
    const auto text {ss.str()};
    T y {B {}};
    bool threw {false};
    try { ss >> y; } catch (const std::exception&) { threw = true; }
    std::printf("%-5s %-10s text=\"%s\" equal=%d fail=%d threw=%d\n", tn, mn, text.c_str(), static_cast<int>(x == y), static_cast<int>(ss.fail()), threw);
}

int main()
{
    const auto dflt = [](std::ios_base&) {};
    const auto hex = [](std::ios_base& s) { s.setf(std::ios_base::hex, std::ios_base::basefield); };
    const auto hexsb = [](std::ios_base& s) { s.setf(std::ios_base::hex, std::ios_base::basefield); s.setf(std::ios_base::showbase | std::ios_base::uppercase); };
    const auto oct = [](std::ios_base& s) { s.setf(std::ios_base::oct, std::ios_base::basefield); };
    const auto p17 = [](std::ios_base& s) { s.precision(17); };
    rt<f64, double>("f64", 1.0 / 3.0, dflt, "default");
    rt<f64, double>("f64", 1.0 / 3.0, p17, "prec17");
    rt<f64, double>("f64", 1e300, dflt, "default");
    rt<f64, double>("f64", std::numeric_limits<double>::infinity(), dflt, "default");
    rt<f64, double>("f64", std::numeric_limits<double>::denorm_min(), p17, "prec17");
    rt<f32, float>("f32", 0.1f, dflt, "default");
    rt<f32, float>("f32", 16777217.0f, dflt, "default");
    rt<i8, std::int8_t>("i8", -1, hex, "hex");
    rt<i8, std::int8_t>("i8", -128, hex, "hex");
    rt<i8, std::int8_t>("i8", -1, oct, "oct");
    rt<i8, std::int8_t>("i8", 127, hex, "hex");
    rt<i16, std::int16_t>("i16", -1, hex, "hex");
    rt<i64, std::int64_t>("i64", -1, hex, "hex");
    rt<i128, boost::int128::int128>("i128", boost::int128::int128 {-255}, hex, "hex");
    rt<i128, boost::int128::int128>("i128", boost::int128::int128 {-255}, hexsb, "hex#X");
    rt<i128, boost::int128::int128>("i128", boost::int128::int128 {INT64_MIN, 0}, hex, "hex");
    rt<i128, boost::int128::int128>("i128", boost::int128::int128 {INT64_MIN, 0}, oct, "oct");
    rt<u128, boost::int128::uint128>("u128", boost::int128::uint128 {UINT64_MAX, UINT64_MAX}, hexsb, "hex#X");
    rt<u128, boost::int128::uint128>("u128", boost::int128::uint128 {UINT64_MAX, UINT64_MAX}, oct, "oct");
    rt<u8, std::uint8_t>("u8", 255, hexsb, "hex#X");

    // float format sanity
    for (const char* spec : {"{}", "{:.2f}", "{:e}", "{:g}", "{:a}", "{:10.3f}", "{:*^12.4e}", "{:+}", "{:L}", "{:08.3f}", "{:{}.{}f}"})
    {
        const double d {3.14159};
        const f64 s {d};
        const float fd {2.5e-3f};
        const f32 fs {fd};
        const bounded_float<0.0, 10.0> b {d};
        const int w {9}, p {2};
        std::string a, r, c, e, g;
        try { a = std::vformat(spec, std::make_format_args(s, w, p)); } catch (const std::format_error&) { a = "ERR"; }
        try { r = std::vformat(spec, std::make_format_args(d, w, p)); } catch (const std::format_error&) { r = "ERR"; }
        try { c = std::vformat(spec, std::make_format_args(fs, w, p)); } catch (const std::format_error&) { c = "ERR"; }
        try { e = std::vformat(spec, std::make_format_args(fd, w, p)); } catch (const std::format_error&) { e = "ERR"; }
        try { g = std::vformat(spec, std::make_format_args(b, w, p)); } catch (const std::format_error&) { g = "ERR"; }
        std::printf("fmt %-12s f64=\"%s\" double=\"%s\" %s | f32=\"%s\" float=\"%s\" %s | bounded %s\n", spec, a.c_str(), r.c_str(), a == r ? "same" : "DIFF", c.c_str(), e.c_str(), c == e ? "same" : "DIFF", g == r ? "same" : "DIFF");
    }
    // other output iterators and entry points
    std::string out {};
    std::format_to(std::back_inserter(out), "{:#x}|{}", u32 {255}, i128 {boost::int128::int128 {-5}});
    char buf[32] {};
    const auto n {std::format_to_n(buf, 31, "{:05}", u16 {42})};
    std::printf("format_to: %s ; format_to_n: %s (%td) ; formatted_size: %zu\n", out.c_str(), buf, n.size, std::formatted_size("{}", u128 {boost::int128::uint128 {UINT64_MAX, UINT64_MAX}}));
    return 0;
}
