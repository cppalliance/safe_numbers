// H1 extension: with a stream type the compiler can see through (custom traits, so no extern template),
// does the uninitialized temporary let an out-of-domain value into a bounded object?
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

struct my_traits : std::char_traits<char>
{
};

using my_istringstream = std::basic_istringstream<char, my_traits>;

template <class B, class U>
[[gnu::noinline]] void probe(const char* name, const U init, const long long lo, const long long hi)
{
    my_istringstream is {std::basic_string<char, my_traits> {}};
    B v {init};
    try
    {
        is >> v;
        const auto raw {static_cast<long long>(static_cast<U>(v))};
        std::printf("%-28s no throw, fail=%d value=%lld %s\n", name, static_cast<int>(is.fail()), raw,
                    (raw < lo || raw > hi) ? "OUT OF DOMAIN" : "");
    }
    catch (const std::exception& e)
    {
        std::printf("%-28s threw %s\n", name, e.what());
    }
}

int main()
{
    probe<bounded_uint<10U, 20U>, std::uint8_t>("bounded_uint<10,20>", std::uint8_t {15}, 10, 20);
    probe<bounded_uint<1000U, 2000U>, std::uint16_t>("bounded_uint<1000,2000>", std::uint16_t {1500}, 1000, 2000);
    probe<bounded_uint<100000U, 200000U>, std::uint32_t>("bounded_uint<1e5,2e5>", 150000U, 100000, 200000);
    probe<bounded_int<-20, -10>, std::int8_t>("bounded_int<-20,-10>", std::int8_t {-15}, -20, -10);
    probe<bounded_int<-200000, -100000>, std::int32_t>("bounded_int<-2e5,-1e5>", -150000, -200000, -100000);
    probe<bounded_int<5000000000LL, 6000000000LL>, std::int64_t>("bounded_int<5e9,6e9>", 5500000000LL, 5000000000LL, 6000000000LL);
    return 0;
}
