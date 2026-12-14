#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
int main() { u128 x{1U}; x += u64{2U}; return 0; }
