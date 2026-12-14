#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstddef>
using namespace boost::safe_numbers;
using U = boost::int128::uint128;
using I = boost::int128::int128;
template <class To, class From>
void conv(const char* name, const From v)
{
    try
    {
        const auto r {static_cast<To>(v)};
        static_cast<void>(r);
        std::printf("%s: ok\n", name);
    }
    catch (const std::exception& e)
    {
        std::printf("%s: threw \"%s\"\n", name, e.what());
    }
}
int main()
{
    const u128 big {U {1U, 0U}};
    const i128 sbig {I {1, 0U}};
    const i128 sneg {I {-2, 0U}};
    conv<std::uint64_t>("u128 -> std::uint64_t", big);
    conv<unsigned long>("u128 -> unsigned long", big);
    conv<std::size_t>("u128 -> std::size_t", big);
    conv<unsigned long long>("u128 -> unsigned long long", big);
    conv<unsigned int>("u128 -> unsigned int", big);
    conv<std::int64_t>("i128 -> std::int64_t", sbig);
    conv<long>("i128 -> long", sbig);
    conv<long>("i128 -> long (negative)", sneg);
    conv<std::ptrdiff_t>("i128 -> std::ptrdiff_t", sbig);
#ifdef PP
    auto c = u128{18'446'744'073'709'551'616};
    static_cast<void>(c);
#endif
    return 0;
}
