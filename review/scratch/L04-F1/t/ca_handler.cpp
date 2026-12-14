#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;

struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

int main()
{
#ifdef SIGNED_DIV
    const basic_i32<wrapping_handler> a {10};
    const basic_i32<wrapping_handler> b {0};
    const auto r {a / b};
    std::printf("%d\n", static_cast<int>(r));
#endif
#ifdef SIGNED_MOD
    const basic_i32<wrapping_handler> a {10};
    const basic_i32<wrapping_handler> b {0};
    const auto r {a % b};
    std::printf("%d\n", static_cast<int>(r));
#endif
#ifdef UNSIGNED_DIV
    const basic_u32<wrapping_handler> a {10U};
    const basic_u32<wrapping_handler> b {0U};
    const auto r {a / b};
    const auto r2 {a % b};
    std::printf("%u %u\n", static_cast<unsigned>(r), static_cast<unsigned>(r2));
#endif
#ifdef SIGNED_MIN
    const basic_i32<wrapping_handler> a {INT32_MIN};
    const basic_i32<wrapping_handler> b {-1};
    const auto r {a / b};
    const auto r2 {a % b};
    std::printf("%d %d\n", static_cast<int>(r), static_cast<int>(r2));
#endif
#ifdef SIGNED_CONSTEXPR
    constexpr auto r {basic_i32<wrapping_handler> {10} / basic_i32<wrapping_handler> {0}};
    std::printf("%d\n", static_cast<int>(r));
#endif
#ifdef SAT_DIV
    const sat_i32 a {10};
    const sat_i32 b {0};
    try { const auto r {a / b}; std::printf("%d\n", static_cast<int>(r)); } catch (const std::domain_error&) { std::printf("domain_error\n"); }
#endif
    return 0;
}
