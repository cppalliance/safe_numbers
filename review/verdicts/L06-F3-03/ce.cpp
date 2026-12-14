// L06-F3-03 constant-evaluation probe (validator). If this TU compiles, the returned 0 is
// produced with no core-language undefined behavior, at compile time as well as at run time.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/bit.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

// Exact result 256; the constant evaluator accepts the call and yields 0.
static_assert(static_cast<std::uint8_t>(bit_ceil(bounded_uint<0U, 200U>{std::uint8_t{150}})) == 0);
static_assert(static_cast<std::uint8_t>(bit_ceil(bounded_uint<0U, 255U>{std::uint8_t{200}})) == 0);

// Control: representable result.
static_assert(static_cast<std::uint8_t>(bit_ceil(bounded_uint<0U, 255U>{std::uint8_t{100}})) == 128);

int main()
{
    return 0;
}
