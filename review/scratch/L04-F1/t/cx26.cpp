#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;

constexpr int probe(const unsigned a, const unsigned b)
{
    try
    {
        const auto r {u8 {static_cast<std::uint8_t>(a)} + u8 {static_cast<std::uint8_t>(b)}};
        return static_cast<int>(static_cast<std::uint8_t>(r));
    }
    catch (const std::overflow_error&)
    {
        return -1;
    }
    catch (...)
    {
        return -2;
    }
}

constexpr int x1 {probe(1, 2)};
constexpr int x2 {probe(255, 1)};

int main()
{
#ifdef __cpp_constexpr_exceptions
    std::printf("__cpp_constexpr_exceptions=%ld\n", static_cast<long>(__cpp_constexpr_exceptions));
#endif
    std::printf("%d %d\n", x1, x2);
    return 0;
}
