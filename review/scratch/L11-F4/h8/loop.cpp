#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;

// Euclid's algorithm on runtime values, then one division.
u32 reduce(u32 a, u32 b)
{
    const u32 num {a};
    while (b != u32 {0U})
    {
        const u32 t {a % b};
        a = b;
        b = t;
    }
    return num / a;
}
