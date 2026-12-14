// H1: operator>> reads an uninitialized temporary when the builtin extraction's sentry fails.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <stdexcept>

using namespace boost::safe_numbers;

template <class T, class U>
void probe(const char* name, const char* text, const U init)
{
    std::istringstream is {text};
    T v {init};
    try
    {
        is >> v;
        std::printf("%-28s text=\"%s\" no throw, fail=%d eof=%d value=%lld\n", name, text,
                    static_cast<int>(is.fail()), static_cast<int>(is.eof()),
                    static_cast<long long>(static_cast<U>(v)));
    }
    catch (const std::exception& e)
    {
        std::printf("%-28s text=\"%s\" THREW %s, fail=%d eof=%d\n", name, text, e.what(),
                    static_cast<int>(is.fail()), static_cast<int>(is.eof()));
    }
}

int main()
{
    probe<bounded_uint<10U, 20U>, std::uint8_t>("bounded_uint<10,20>", "", std::uint8_t {15});
    probe<bounded_uint<10U, 20U>, std::uint8_t>("bounded_uint<10,20>", "abc", std::uint8_t {15});
    probe<bounded_uint<1000U, 2000U>, std::uint16_t>("bounded_uint<1000,2000>", "", std::uint16_t {1500});
    probe<bounded_uint<100000U, 200000U>, std::uint32_t>("bounded_uint<1e5,2e5>", "", 150000U);
    probe<bounded_int<-20, -10>, std::int8_t>("bounded_int<-20,-10>", "", std::int8_t {-15});
    probe<bounded_int<-20, -10>, std::int8_t>("bounded_int<-20,-10>", "   ", std::int8_t {-15});
    probe<bounded_int<-200000, -100000>, std::int32_t>("bounded_int<-2e5,-1e5>", "", -150000);
    probe<u32, std::uint32_t>("u32", "", 7U);
    probe<i32, std::int32_t>("i32", "", 7);
    probe<u8, std::uint8_t>("u8", "", std::uint8_t {7});
    probe<i64, std::int64_t>("i64", "  ", std::int64_t {7});
    return 0;
}
