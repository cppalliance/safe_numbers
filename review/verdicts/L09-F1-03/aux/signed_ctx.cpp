// Context probe only: does the signed operator / on a handler type build with the macro?
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdint>
#include <cstdio>

namespace sn = boost::safe_numbers;

struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const sn::error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

int main()
{
#if SN_PROBE == 1
    const sn::basic_i32<wrapping_handler> a {10};
    const sn::basic_i32<wrapping_handler> z {0};
    const auto q {a / z};
    std::printf("signed handler 10 / 0 = %d\n", static_cast<int>(static_cast<std::int32_t>(q)));
#elif SN_PROBE == 2
    const sn::basic_u32<wrapping_handler> a {4000000000U};
    const auto s {a + a};
    std::printf("unsigned handler add overflow = %u\n", static_cast<unsigned>(static_cast<std::uint32_t>(s)));
#endif
    return 0;
}
