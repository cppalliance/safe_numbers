// H1 in-process oracle: the same extraction from the same exhausted stream gives different results
// depending on what an unrelated earlier call left on the stack.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <stdexcept>

using namespace boost::safe_numbers;

// Fills a stack region with one byte value and returns. Writing a local volatile array is defined.
[[gnu::noinline]] void prime_stack(const unsigned char byte)
{
    volatile unsigned char buf[32768];
    for (std::size_t i {}; i < sizeof(buf); ++i)
    {
        buf[i] = byte;
    }
}

struct outcome
{
    bool threw {};
    bool fail {};
    long long value {};
};

template <class T, class U>
[[gnu::noinline]] auto extract(std::istringstream& is, const U init) -> outcome
{
    outcome o {};
    T v {init};
    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        o.threw = true;
    }
    o.fail = is.fail();
    o.value = static_cast<long long>(static_cast<U>(v));
    return o;
}

template <class T, class U>
auto run(const char* name, const char* text, const U init, const unsigned char b1, const unsigned char b2) -> int
{
    std::istringstream is1 {text};
    prime_stack(b1);
    const auto o1 {extract<T, U>(is1, init)};
    std::istringstream is2 {text};
    prime_stack(b2);
    const auto o2 {extract<T, U>(is2, init)};

    std::printf("%-26s text=\"%s\" run1: threw=%d fail=%d value=%lld | run2: threw=%d fail=%d value=%lld\n", name, text,
                static_cast<int>(o1.threw), static_cast<int>(o1.fail), o1.value,
                static_cast<int>(o2.threw), static_cast<int>(o2.fail), o2.value);
    return (o1.threw != o2.threw || o1.value != o2.value) ? 1 : 0;
}

int main()
{
    auto bad {0};
    bad |= run<u32, std::uint32_t>("u32", "", 7U, 0x11, 0x22);
    bad |= run<i32, std::int32_t>("i32", "", 7, 0x11, 0x22);
    bad |= run<u8, std::uint8_t>("u8", "", std::uint8_t {7}, 0x11, 0x22);
    bad |= run<i64, std::int64_t>("i64", "  ", std::int64_t {7}, 0x11, 0x22);
    bad |= run<f64, double>("f64", "", 7.0, 0x11, 0x22);
    bad |= run<bounded_uint<10U, 20U>, std::uint8_t>("bounded_uint<10,20>", "", std::uint8_t {12}, 0x11, 0x00);
    bad |= run<bounded_uint<1000U, 5000U>, std::uint16_t>("bounded_uint<1000,5000>", "", std::uint16_t {1500}, 0x11, 0x22);
    bad |= run<bounded_int<-20, 20>, std::int8_t>("bounded_int<-20,20>", " ", std::int8_t {3}, 0x11, 0x22);
    bad |= run<bounded_float<0.0, 1.0>, double>("bounded_float<0,1>", "", 0.5, 0x11, 0x00);
    bad |= run<u128, std::uint64_t>("u128", "", std::uint64_t {7}, 0x11, 0x22);
    // control: a valid number must not depend on the stack
    bad |= 2 * run<u32, std::uint32_t>("u32 control", "41", 7U, 0x11, 0x22);
    std::printf("bad=%d\n", bad);
    return bad;
}
