#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
bounded_uint<u8{0}, u8{100}> x {u8{5}};
int main() { return 0; }
