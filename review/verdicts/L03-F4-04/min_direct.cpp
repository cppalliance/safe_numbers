// L03-F4-04 validator: the plain form a user would write. Expected to compile in every mode from
// C++20 on, with the literal values of the builtin types (uint8_t: denorm_absent, double: denorm_present).
#include <boost/safe_numbers.hpp>

#include <limits>

static_assert(std::numeric_limits<boost::safe_numbers::u8>::has_denorm == std::denorm_absent);
static_assert(!std::numeric_limits<boost::safe_numbers::u8>::has_denorm_loss);
static_assert(std::numeric_limits<boost::safe_numbers::f64>::has_denorm == std::denorm_present);

int main()
{
    return 0;
}
