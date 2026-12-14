// Sibling check: ipow on a handler type whose on_error returns 42 (not part of the finding).
// Shows whether another utility returns "the value on_error returned" or a composition.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

namespace
{

auto g_count {0};

struct fixed_handler
{
    template <class T>
    constexpr auto on_error(const error_kind, const T, const char*) const noexcept -> T
    {
        if (!std::is_constant_evaluated())
        {
            ++g_count;
        }
        return T {42};
    }
};

using f32h = basic_u32<fixed_handler>;

volatile std::uint32_t v_base {65536U};
volatile std::uint32_t v_exp {3U};

} // namespace

int main()
{
    const f32h base {static_cast<std::uint32_t>(v_base)};
    const f32h exp {static_cast<std::uint32_t>(v_exp)};
    const auto p {static_cast<std::uint32_t>(ipow(base, exp))};
    // 65536^3 is not representable; one inner multiplication fails and returns 42
    std::printf("ipow(65536, 3), on_error returns 42: calls=%d result=%u\n", g_count, static_cast<unsigned>(p));
    return 0;
}
