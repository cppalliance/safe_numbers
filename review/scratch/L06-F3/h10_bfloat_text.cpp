// bounded_float text input: can NaN or an out-of-domain value be stored through from_chars or operator>>?
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <sstream>
#include <stdexcept>
using namespace boost::safe_numbers;
constexpr double dinf {std::numeric_limits<double>::infinity()};
template <class B>
void probe(const char* name, const char* text, const double lo, const double hi)
{
    for (int mode {}; mode < 2; ++mode)
    {
        B v {0.5};
        try
        {
            if (mode == 0)
            {
                const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v)};
                std::printf("%-22s from_chars(\"%s\"): ec=%d", name, text, static_cast<int>(r.ec));
            }
            else
            {
                std::istringstream is {text};
                is >> v;
                std::printf("%-22s operator>>(\"%s\"): fail=%d", name, text, static_cast<int>(is.fail()));
            }
            const double raw {static_cast<double>(v)};
            std::printf(" value=%g%s\n", raw, (std::isnan(raw) || raw < lo || raw > hi) ? "  OUT OF DOMAIN" : "");
        }
        catch (const std::exception& e)
        {
            const double raw {static_cast<double>(v)};
            std::printf(" threw %s; value=%g%s\n", e.what(), raw, (std::isnan(raw) || raw < lo || raw > hi) ? "  OUT OF DOMAIN" : "");
        }
    }
}
int main()
{
    for (const char* t : {"nan", "-nan", "nan(snan)", "inf", "-inf", "1e400", "0.25", "2.5", "abc", ""})
    {
        probe<bounded_float<0.0, 1.0>>("bounded_float<0,1>", t, 0.0, 1.0);
        probe<bounded_float<0.0, dinf>>("bounded_float<0,inf>", t, 0.0, dinf);
    }
    return 0;
}
