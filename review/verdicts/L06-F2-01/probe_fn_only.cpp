// Probe: a TU that holds only the function. Nothing calls it, so no argument is known.
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>

using namespace boost::safe_numbers;

u32 scale(const u32 x, const bounded_uint<40U, 50U> count, const bool do_shift)
{
    return do_shift ? x << static_cast<u32>(count) : x;
}

// The docs example of a runtime operation that must not be diagnosed (compile_time_checks.adoc:71)
u32 ok(const u32 a, const u32 b)
{
    return a / b;
}
