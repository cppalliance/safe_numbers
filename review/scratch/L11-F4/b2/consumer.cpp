#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
u32 bad_div() { return u32{10} / u32{0}; }
