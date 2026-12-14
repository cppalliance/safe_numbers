// Probe: compound assignment with an operand that converts implicitly to the safe type
#include <boost/safe_numbers.hpp>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <functional>

using namespace boost::safe_numbers;

struct sensor
{
    u32 reading {7U};
    operator u32() const noexcept { return reading; }
};

int main()
{
    u32 a {10U};
    u32 b {3U};
#if CASE == 0
    a = a + std::ref(b);
    std::printf("binary via ref: %u\n", static_cast<unsigned>(a));
    a &= std::ref(b);
    a <<= std::ref(b);
    std::printf("bitwise compound via ref: %u\n", static_cast<unsigned>(a));
    bounded_uint<0U, 100U> x {std::uint8_t {10}};
    bounded_uint<0U, 100U> y {std::uint8_t {3}};
    x += std::ref(y);
    std::printf("bounded compound via ref: %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(x)));
    std::atomic<u32> at {b};
    a = a + at;
    const sensor s;
    a = a * s;
    std::printf("atomic and class binary: %u\n", static_cast<unsigned>(a));
#elif CASE == 1
    a += std::ref(b);
#elif CASE == 2
    a -= std::cref(b);
#elif CASE == 3
    std::atomic<u32> at {b};
    a += at;
#elif CASE == 4
    const sensor s;
    a *= s;
#elif CASE == 5
    i64 c {5};
    i64 d {2};
    c %= std::ref(d);
#elif CASE == 6
    sat_u8 c {std::uint8_t {5}};
    sat_u8 d {std::uint8_t {2}};
    c /= std::ref(d);
#elif CASE == 7
    a += {};
#endif
    std::printf("%u\n", static_cast<unsigned>(a));
    return 0;
}
