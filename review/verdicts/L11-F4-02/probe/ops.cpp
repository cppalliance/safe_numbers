// Probe: one (control) or two constant violations of one operator in main, each in a try block.
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>

using namespace boost::safe_numbers;

#if OP == 1
#  define FIRST  u32{10U} / u32{0U}
#  define SECOND u32{20U} / u32{0U}
#elif OP == 2
#  define FIRST  u8{200U} + u8{100U}
#  define SECOND u8{255U} + u8{1U}
#elif OP == 3
#  define FIRST  u32{1U} << u32{40U}
#  define SECOND u32{1U} << u32{32U}
#elif OP == 4
#  define FIRST  i32{INT32_MIN} / i32{-1}
#  define SECOND i32{INT32_MIN} / i32{-1}
#elif OP == 5
#  define FIRST  u32{10U} % u32{0U}
#  define SECOND u32{20U} % u32{0U}
#elif OP == 6
#  define FIRST  u32{1U} - u32{2U}
#  define SECOND u32{3U} - u32{4U}
#elif OP == 7
#  define FIRST  u32{65536U} * u32{65536U}
#  define SECOND u32{65537U} * u32{65537U}
#elif OP == 8
#  define FIRST  i32{10} / i32{0}
#  define SECOND i32{20} / i32{0}
#elif OP == 9
#  define FIRST  u64{10U} / u64{0U}
#  define SECOND u64{20U} / u64{0U}
#elif OP == 10
#  define FIRST  i32{INT32_MAX} + i32{1}
#  define SECOND i32{INT32_MAX} + i32{2}
#endif

int main()
{
    int caught {0};
    try { static_cast<void>(FIRST); } catch (const std::exception&) { ++caught; }
#if SN_COUNT >= 2
    try { static_cast<void>(SECOND); } catch (const std::exception&) { ++caught; }
#endif
#if SN_COUNT >= 3
    try { static_cast<void>(SECOND); } catch (const std::exception&) { ++caught; }
#endif
#if SN_COUNT >= 4
    try { static_cast<void>(SECOND); } catch (const std::exception&) { ++caught; }
#endif
#if SN_COUNT >= 5
    try { static_cast<void>(SECOND); } catch (const std::exception&) { ++caught; }
#endif
#if SN_COUNT >= 6
    try { static_cast<void>(SECOND); } catch (const std::exception&) { ++caught; }
#endif
#if SN_COUNT >= 7
    try { static_cast<void>(SECOND); } catch (const std::exception&) { ++caught; }
#endif
#if SN_COUNT >= 8
    try { static_cast<void>(SECOND); } catch (const std::exception&) { ++caught; }
#endif
    std::printf("built; caught=%d of %d\n", caught, SN_COUNT);
    return 0;
}
