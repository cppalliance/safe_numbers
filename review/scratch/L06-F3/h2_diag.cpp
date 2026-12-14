#include <boost/safe_numbers.hpp>
#include <cstdint>
using namespace boost::safe_numbers;
using b64 = bounded_int<-5000000000LL, 5000000000LL>;
constexpr float f {static_cast<float>(b64 {std::int64_t {5}})};
int main() { return f > 0 ? 0 : 1; }
