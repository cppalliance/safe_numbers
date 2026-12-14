#include <boost/safe_numbers.hpp>
#include <functional>
using namespace boost::safe_numbers;
int main() { u8 a {1}; auto r = std::ref(a) + 1; (void)r; return 0; }
