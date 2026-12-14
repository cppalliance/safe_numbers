#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <iostream>
using namespace boost::safe_numbers;
int main() { auto r = u64{5}; std::cout << r << "\n"; return 0; }
