#include "emu_config.hpp"
#include <boost/safe_numbers/signed_integers.hpp>
#include <cstdio>
#include <cstdint>
#include <limits>
namespace bsn = boost::safe_numbers;
static int calls {0};
static int kind {-1};
static long long fb {-7};
struct rec_h
{
    template <typename T>
    constexpr auto on_error(const bsn::error_kind k, const T value, const char*) const noexcept -> T
    {
        if (!std::is_constant_evaluated())
        {
            ++calls;
            kind = static_cast<int>(k);
            fb = static_cast<long long>(value);
        }
        return value;
    }
};
template <class T>
[[gnu::noinline]] T opaque(T v)
{
    asm volatile("" : : "r"(&v) : "memory");
    return v;
}
int main()
{
    using r64 = bsn::basic_i64<rec_h>;
    const std::int64_t mx {std::numeric_limits<std::int64_t>::max()};
    const std::int64_t mn {std::numeric_limits<std::int64_t>::min()};
    const std::int64_t in[][2] {{mx, 2}, {mn, -1}, {3037000500, 3037000500}, {-3037000500, 3037000500}, {mx, mx}, {mn, 3}, {3037000500, -3037000500}, {-3037000500, -3037000500}};
    for (const auto& p : in)
    {
        calls = 0;
        kind = -1;
        const auto r {r64 {opaque(p[0])} * r64 {opaque(p[1])}};
        std::printf("%lld * %lld -> %lld calls %d kind %d (0 overflow, 1 underflow) fallback %lld\n", static_cast<long long>(p[0]), static_cast<long long>(p[1]), static_cast<long long>(static_cast<std::int64_t>(r)), calls, kind, fb);
    }
    return 0;
}
