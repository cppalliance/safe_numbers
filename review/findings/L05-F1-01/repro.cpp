// L05-F1-01 reproducer: overflowing i64 multiplication on a handler type through the Windows
// intrinsic branch of signed_integer_basis.hpp.
//
// With cl.exe (MSVC, not clang-cl) this TU uses the library as shipped.
//
// With GCC or Clang it is NOT an MSVC run. Those compilers never take the Windows branch, because
// detail/config.hpp selects it with two values it computes only under cl.exe:
//   BOOST_SAFE_NUMBERS_HAS_BUILTIN(x) is 0     (config.hpp:14-18, no __has_builtin)
//   BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN   (config.hpp:29-31, _M_AMD64)
// So this TU pre-defines the include guard of detail/config.hpp, sets those two values, and
// repeats the header's remaining definitions as a GCC or Clang host build gets them. Every other
// library header is compiled unchanged. See claim.md.

#if !defined(_MSC_VER) || defined(__clang__)

#define BOOST_SAFENUMBERS_CONFIG_HPP

// The two values of the cl.exe x64 configuration
#define BOOST_SAFE_NUMBERS_HAS_BUILTIN(x) 0
#define BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN

// The rest of detail/config.hpp, host GCC or Clang form
#define BOOST_SAFE_NUMBERS_EXPORT
#define BOOST_SAFE_NUMBERS_UNREACHABLE __builtin_unreachable()
#define BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT 1
#define BOOST_SAFE_NUMBERS_HOST_DEVICE
#define BOOST_SAFE_NUMBERS_NOINLINE __attribute__((__noinline__))
#define BOOST_SAFE_NUMBERS_COLD __attribute__((__cold__))
#if defined(__clang__)
#  define BOOST_SAFE_NUMBERS_ASSUME(cond) __builtin_assume(cond)
#else
#  define BOOST_SAFE_NUMBERS_ASSUME(cond) do { if (!(cond)) { __builtin_unreachable(); } } while (false)
#endif

namespace boost::safe_numbers::detail {

template <typename...>
inline constexpr auto dependent_false {false};

} // namespace boost::safe_numbers::detail

#endif

#include <boost/safe_numbers/signed_integers.hpp>
#include <array>
#include <cinttypes>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

// The handler of doc/modules/ROOT/pages/policies.adoc:145-155
struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using wrap_i64 = basic_i64<wrapping_handler>;
using wrap_i32 = basic_i32<wrapping_handler>;

struct input
{
    std::int64_t a;
    std::int64_t b;
};

constexpr auto i64_max {std::numeric_limits<std::int64_t>::max()};
constexpr auto i64_min {std::numeric_limits<std::int64_t>::min()};

// Every product is outside the i64 range
constexpr std::array<input, 6> inputs {{
    {i64_max, 2},
    {i64_min, -1},
    {3037000500, 3037000500},
    {-3037000500, 3037000500},
    {i64_max, i64_max},
    {i64_min, 3},
}};

// The same expression in constant evaluation
constexpr auto constant_results {[]
{
    std::array<std::int64_t, inputs.size()> r {};
    for (std::size_t i {0}; i < inputs.size(); ++i)
    {
        r[i] = static_cast<std::int64_t>(wrap_i64 {inputs[i].a} * wrap_i64 {inputs[i].b});
    }
    return r;
}()};

// Hides a value from the optimizer without compiler extensions
template <typename T>
auto runtime_value(const T v) -> T
{
    volatile T hidden {v};
    return hidden;
}

// wrap(R): the product modulo 2^64, computed in unsigned arithmetic
constexpr auto wrapped_product(const std::int64_t a, const std::int64_t b) -> std::int64_t
{
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(a) * static_cast<std::uint64_t>(b));
}

int main()
{
    auto violations {0};

    for (std::size_t i {0}; i < inputs.size(); ++i)
    {
        const wrap_i64 a {runtime_value(inputs[i].a)};
        const wrap_i64 b {runtime_value(inputs[i].b)};
        const auto got {static_cast<std::int64_t>(a * b)};
        const auto want {wrapped_product(inputs[i].a, inputs[i].b)};

        if (got != want)
        {
            ++violations;
            std::printf("VIOLATION: basic_i64<wrapping_handler> {%" PRId64 "} * {%" PRId64 "} returns %" PRId64
                        " at runtime; wrap(R) is %" PRId64 " (0x%016" PRIx64 "); constant evaluation gives %" PRId64 "\n",
                        inputs[i].a, inputs[i].b, got, want, static_cast<std::uint64_t>(want), constant_results[i]);
        }

        if (constant_results[i] != want)
        {
            ++violations;
            std::printf("VIOLATION: constant evaluation of {%" PRId64 "} * {%" PRId64 "} gives %" PRId64 ", wrap(R) is %" PRId64 "\n",
                        inputs[i].a, inputs[i].b, constant_results[i], want);
        }
    }

    // Controls through the same preprocessor branch: the 32 bit handler type and the i64
    // overflowing_mul deliver the wrapped product
    const wrap_i32 c {runtime_value(std::numeric_limits<std::int32_t>::max())};
    const wrap_i32 d {runtime_value(std::int32_t {2})};
    const auto control_32 {static_cast<std::int32_t>(c * d)};
    const auto control_ovf {overflowing_mul(i64 {runtime_value(i64_max)}, i64 {runtime_value(std::int64_t {2})})};
    std::printf("control: basic_i32<wrapping_handler> {INT32_MAX} * {2} = %d (wrap(R) is -2)\n", control_32);
    std::printf("control: overflowing_mul(i64 {INT64_MAX}, i64 {2}) = (%" PRId64 ", %s) (wrap(R) is -2)\n",
                static_cast<std::int64_t>(control_ovf.first), control_ovf.second ? "true" : "false");

    if (violations == 0)
    {
        std::printf("no violation: every handler result equals wrap(R)\n");
    }

    return violations == 0 ? 0 : 1;
}
