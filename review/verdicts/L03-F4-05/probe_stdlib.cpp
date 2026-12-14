// Probe: does the conversion to _BitInt exist with this standard library, and what does it return.
// With libstdc++ the build fails with "no matching conversion": the target is rejected there.
#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <exception>
#include <type_traits>

using namespace boost::safe_numbers;

template <typename Target, typename Source>
concept converts_to = requires(const Source s) { static_cast<Target>(s); };

volatile std::uint8_t in_u8 {200};

int main()
{
    using ub7 = unsigned _BitInt(7);
#if defined(_LIBCPP_VERSION)
    std::puts("stdlib: libc++");
#elif defined(__GLIBCXX__)
    std::printf("stdlib: libstdc++ %d\n", __GLIBCXX__);
#endif
    std::printf("clang %d.%d\n", __clang_major__, __clang_minor__);
    std::printf("is_unsigned_v<ub7>=%d is_integral_v<ub7>=%d\n", static_cast<int>(std::is_unsigned_v<ub7>), static_cast<int>(std::is_integral_v<ub7>));
    std::printf("u8 -> ub7 compiles: %d\n", static_cast<int>(converts_to<ub7, u8>));
    if constexpr (converts_to<ub7, u8>)
    {
        try
        {
            const auto got {static_cast<long long>(static_cast<ub7>(u8 {in_u8}))};
            std::printf("u8 {200} -> ub7 returned %lld\n", got);
        }
        catch (const std::exception& e)
        {
            std::printf("u8 {200} -> ub7 threw: %s\n", e.what());
        }
    }
    return 0;
}
