#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;
using boost::int128::int128;
using b128 = bounded_int<int128 {-1, 0}, int128 {1, 0}>;
template <class F>
void probe(const char* n, std::int64_t x)
{
    try
    {
        const b128 v {int128 {sn::opaque(x)}};
        std::printf("%s(b128{%lld}) = %g\n", n, static_cast<long long>(x), static_cast<double>(static_cast<F>(v)));
    }
    catch (const std::exception& e)
    {
        std::printf("%s(b128{%lld}) threw %s\n", n, static_cast<long long>(x), e.what());
    }
}
int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    probe<double>("double", 5); probe<double>("double", -1); probe<float>("float", 5); probe<float>("float", -1);
    return 0;
}
