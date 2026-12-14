#include <boost/safe_numbers.hpp>
#include <type_traits>
#include <iostream>

using namespace boost::safe_numbers;

int main()
{
    std::cout << "bounded_uint default constructible: " << std::is_default_constructible_v<bounded_uint<1U, 10U>> << "\n";
    std::cout << "bounded_int default constructible: " << std::is_default_constructible_v<bounded_int<-5, 5>> << "\n";
#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
    std::cout << "bounded_float default constructible: " << std::is_default_constructible_v<bounded_float<1.0, 2.0>> << "\n";
#endif
    return 0;
}
