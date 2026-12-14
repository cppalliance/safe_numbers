#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
int main() { auto r = widening_mul(u64{1U}, u64{2U}); (void)r; return 0; }
