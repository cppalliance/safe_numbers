// Probe: float from_chars on failure
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <limits>

using namespace boost::safe_numbers;

const char* en(std::errc e)
{
    return e == std::errc {} ? "ok" : e == std::errc::invalid_argument ? "invalid_argument" : e == std::errc::result_out_of_range ? "result_out_of_range" : "other";
}

template <class T, class B>
void probe(const char* tn, const char* text, boost::charconv::chars_format fmt = boost::charconv::chars_format::general)
{
    T v {B {1.5}};
    const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v, fmt)};
    B s {1.5};
    const auto sr {std::from_chars(text, text + std::strlen(text), s)};
    B bc {1.5};
    const auto br {boost::charconv::from_chars(text, text + std::strlen(text), bc, fmt)};
    std::printf("%-4s \"%s\": safe ec=%s ptr=%td value=%a | std ec=%s ptr=%td value=%a | boost ec=%s ptr=%td value=%a\n", tn, text,
                en(r.ec), r.ptr - text, static_cast<double>(static_cast<B>(v)),
                en(sr.ec), sr.ptr - text, static_cast<double>(s),
                en(br.ec), br.ptr - text, static_cast<double>(bc));
}

int main()
{
    for (const char* t : {"xyz", "", "1e400", "-1e400", "1e-400", "-1e-400", "1e39", "1e-50", "inf", "nan", "-inf", "infinity", "nan(123)", "1.5", "+1.5", " 1.5", "0x1p3", "1e", "1e+", ".", "-", "1e40", "3.4028236e38", "1e-46"})
    {
        probe<f64, double>("f64", t);
        probe<f32, float>("f32", t);
    }
    return 0;
}
