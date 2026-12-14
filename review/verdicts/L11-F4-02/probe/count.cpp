// Probe: N constant zero-divisor divisions in main, each in its own try block.
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef N
#  error "define N"
#endif

int main()
{
    int caught {0};
    try { static_cast<void>(u32{10U} / u32{0U}); } catch (const std::domain_error&) { ++caught; }
#if N >= 2
    try { static_cast<void>(u32{20U} / u32{0U}); } catch (const std::domain_error&) { ++caught; }
#endif
#if N >= 3
    try { static_cast<void>(u32{30U} / u32{0U}); } catch (const std::domain_error&) { ++caught; }
#endif
#if N >= 4
    try { static_cast<void>(u32{40U} / u32{0U}); } catch (const std::domain_error&) { ++caught; }
#endif
#if N >= 5
    try { static_cast<void>(u32{50U} / u32{0U}); } catch (const std::domain_error&) { ++caught; }
#endif
    std::printf("built; caught=%d of %d\n", caught, N);
    return 0;
}
