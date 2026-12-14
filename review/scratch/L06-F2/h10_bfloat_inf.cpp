// H10: bounded_float with an infinite bound: an IEEE result of +inf lies in [Min, Max]
#include <boost/safe_numbers/bounded_floats.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

template <typename F>
void run(const char* name, F f)
{
    try
    {
        std::printf("%-28s -> %g\n", name, static_cast<double>(f()));
    }
    catch (const std::overflow_error& e) { std::printf("%-28s -> overflow_error: %s\n", name, e.what()); }
    catch (const std::underflow_error& e) { std::printf("%-28s -> underflow_error: %s\n", name, e.what()); }
    catch (const std::domain_error& e) { std::printf("%-28s -> domain_error: %s\n", name, e.what()); }
}

int main()
{
    using b_t = bounded_float<0.0, std::numeric_limits<double>::infinity()>;
    const b_t big {sn::opaque(std::numeric_limits<double>::max())};
    const b_t inf {sn::opaque(std::numeric_limits<double>::infinity())};
    const b_t one {sn::opaque(1.0)};
    run("max + max", [&] { return big + big; });
    run("max * max", [&] { return big * big; });
    run("inf + 1", [&] { return inf + one; });
    run("inf * 1", [&] { return inf * one; });
    run("1 / inf", [&] { return one / inf; });
    run("construct inf", [&] { return inf; });
    return 0;
}
