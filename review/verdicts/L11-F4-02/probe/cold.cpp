// Probe: constant zero divisors on cold paths of an ordinary external-linkage function.
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

void risky(int v);

#if SHAPE == 1
// control: one violation in one catch handler
u32 g(u32 n, int v)
{
    u32 r {n};
    try { risky(v); } catch (const std::runtime_error&) { r = n / u32{0U}; }
    return r;
}
#elif SHAPE == 2
// two violations in two catch handlers
u32 g(u32 n, int v)
{
    u32 r {n};
    try { risky(v); } catch (const std::runtime_error&) { r = n / u32{0U}; }
    try { risky(v + 1); } catch (const std::logic_error&) { r = (n + n) / u32{0U}; }
    return r;
}
#elif SHAPE == 3
// one violation in a catch handler next to one fine division on the hot path
u32 g(u32 n, int v)
{
    u32 r {u32{1000U} / n};
    try { risky(v); } catch (const std::runtime_error&) { r = n / u32{0U}; }
    return r;
}
#elif SHAPE == 4
// one violation in a catch handler next to two fine divisions on the hot path
u32 g(u32 n, int v)
{
    u32 r {u32{1000U} / n};
    r = r + u32{2000U} / (n + n);
    try { risky(v); } catch (const std::runtime_error&) { r = n / u32{0U}; }
    return r;
}
#endif

void risky(int v) { if (v == 12345) { throw std::runtime_error("x"); } }

int main(int argc, char**)
{
    std::printf("built; %u\n", static_cast<unsigned>(g(u32{static_cast<unsigned>(argc)}, argc)));
    return 0;
}
