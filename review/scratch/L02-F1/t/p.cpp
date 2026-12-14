#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
int main() { auto r = to_be_bytes(u128{5}); (void)r; return 0; }
