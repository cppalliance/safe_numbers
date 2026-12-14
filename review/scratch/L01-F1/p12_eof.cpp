// Probe: extraction from an exhausted stream; does the stored value track stack contents?
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <sstream>
#include <cstdio>
#include <cstring>
#include <stdexcept>

using namespace boost::safe_numbers;

[[gnu::noinline]] void poison(const unsigned char pattern)
{
    volatile unsigned char pad[16384];
    for (std::size_t i {0}; i < sizeof(pad); ++i)
    {
        pad[i] = pattern;
    }
}

template <class T>
[[gnu::noinline]] void extract(std::istream& is, T& v, bool& threw)
{
    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        threw = true;
    }
}

template <class T, class B>
void probe(const char* tn, const B init)
{
    for (const unsigned char p : {0x0F, 0x33, 0xAB})
    {
        std::istringstream is {"1"};
        T v {init};
        bool threw {false};
        extract(is, v, threw);   // reads 1, hits end of input
        poison(p);
        extract(is, v, threw);   // nothing left
        const auto got {static_cast<long long>(static_cast<B>(v))};
        std::printf("%-22s poison=0x%02X -> value=%lld (0x%llx) threw=%d fail=%d\n", tn, static_cast<unsigned>(p), got, static_cast<unsigned long long>(got), threw, is.fail());
    }
}

int main()
{
    probe<u8, std::uint8_t>("u8", 1);
    probe<i8, std::int8_t>("i8", 1);
    probe<u16, std::uint16_t>("u16", 1);
    probe<u32, std::uint32_t>("u32", 1);
    probe<i32, std::int32_t>("i32", 1);
    probe<u64, std::uint64_t>("u64", 1);
    probe<i64, std::int64_t>("i64", 1);
    probe<u128, std::uint64_t>("u128", 1);
    probe<f64, double>("f64", 1.0);
    probe<bounded_uint<1U, 20U>, std::uint8_t>("bounded_uint<1,20>", 1);
    probe<bounded_int<-20, 20>, std::int8_t>("bounded_int<-20,20>", 1);
    probe<bounded_uint<1U, 1000U>, std::uint16_t>("bounded_uint<1,1000>", 1);
    for (const unsigned char p : {0x0F, 0xAB})
    {
        std::istringstream is {"1"};
        unsigned x {5};
        bool threw {false};
        extract(is, x, threw);
        poison(p);
        extract(is, x, threw);
        std::printf("builtin unsigned         poison=0x%02X -> value=%u fail=%d\n", static_cast<unsigned>(p), x, is.fail());
    }
    return 0;
}
