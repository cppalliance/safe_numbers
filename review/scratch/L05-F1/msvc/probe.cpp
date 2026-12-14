#include "emu_config.hpp"
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdio>
#include <cstdint>
#include <limits>

namespace bsn = boost::safe_numbers;

struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const bsn::error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using wrap_i64 = bsn::basic_i64<wrapping_handler>;
using wrap_i32 = bsn::basic_i32<wrapping_handler>;

template <class T>
[[gnu::noinline]] T opaque(T v)
{
    asm volatile("" : : "r"(&v) : "memory");
    return v;
}

int main()
{
    const wrap_i64 a {opaque(std::numeric_limits<std::int64_t>::max())};
    const wrap_i64 b {opaque(std::int64_t {2})};
    const auto r {a * b};
    constexpr auto c {wrap_i64 {std::numeric_limits<std::int64_t>::max()} * wrap_i64 {2}};
    std::printf("runtime %lld constexpr %lld\n", static_cast<long long>(static_cast<std::int64_t>(r)), static_cast<long long>(static_cast<std::int64_t>(c)));
    const wrap_i32 a3 {opaque(std::numeric_limits<std::int32_t>::max())};
    const wrap_i32 b3 {opaque(std::int32_t {2})};
    std::printf("i32 runtime %d\n", static_cast<std::int32_t>(a3 * b3));
    return 0;
}
