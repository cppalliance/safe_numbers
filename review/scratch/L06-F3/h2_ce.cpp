#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include <cstdio>
#include <cstdint>

using namespace boost::safe_numbers;
using b64 = bounded_int<-5000000000LL, 5000000000LL>;
using b32 = bounded_int<-100000, 100000>;
using b128 = bounded_int<boost::int128::int128 {-1, 0}, boost::int128::int128 {1, 0}>;

int main()
{
    std::printf("float(b64{5}) constant: %d\n", static_cast<int>(SN_IS_CONSTANT(static_cast<float>(b64 {std::int64_t {5}}))));
    std::printf("float(b32{5}) constant: %d\n", static_cast<int>(SN_IS_CONSTANT(static_cast<float>(b32 {5}))));
    std::printf("int32(b64{5}) constant: %d\n", static_cast<int>(SN_IS_CONSTANT(static_cast<std::int32_t>(b64 {std::int64_t {5}}))));
    std::printf("double(b64{5}) constant: %d\n", static_cast<int>(SN_IS_CONSTANT(static_cast<double>(b64 {std::int64_t {5}}))));
    std::printf("double(b128{5}) constant: %d\n", static_cast<int>(SN_IS_CONSTANT(static_cast<double>(b128 {boost::int128::int128 {5}}))));
    std::printf("float(b128{5}) constant: %d\n", static_cast<int>(SN_IS_CONSTANT(static_cast<float>(b128 {boost::int128::int128 {5}}))));
    std::printf("int64(b128{5}) constant: %d\n", static_cast<int>(SN_IS_CONSTANT(static_cast<std::int64_t>(b128 {boost::int128::int128 {5}}))));
    return 0;
}
