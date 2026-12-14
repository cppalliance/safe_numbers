#include <boost/safe_numbers/limits.hpp>
int main()
{
    using namespace boost::safe_numbers;
    return (std::numeric_limits<u8>::max() == u8 {std::uint8_t {255}} && std::numeric_limits<i128>::min() < i128 {} &&
            std::numeric_limits<f32>::max() > f32 {1.0f} && std::numeric_limits<bounded_uint<1U, 5U>>::min() == bounded_uint<1U, 5U> {std::uint8_t {1}}) ? 0 : 1;
}
