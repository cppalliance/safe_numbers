// Example for the constexpr kit: boundary inputs evaluated in constant evaluation and at runtime.
// Prints "VIOLATION: ..." per disagreement and exits 1 if there is any, else 0.
// Extend it by adding an Op type and a compare<...>() line.

#include <boost/safe_numbers.hpp>
#include "constexpr/kit.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>

using namespace boost::safe_numbers;

struct mul_op
{
    template <class T>
    static constexpr auto apply(const T a, const T b)
    {
        return a * b;
    }
};

struct add_op
{
    template <class T>
    static constexpr auto apply(const T a, const T b)
    {
        return a + b;
    }
};

struct checked_mul_op
{
    template <class T>
    static constexpr auto apply(const T a, const T b)
    {
        return checked_mul(a, b);
    }
};

struct overflowing_sub_op
{
    template <class T>
    static constexpr auto apply(const T a, const T b)
    {
        return overflowing_sub(a, b);
    }
};

static constexpr auto in_u64 {sn::ce::cross<std::uint64_t, 20>()};
static constexpr auto in_i64 {sn::ce::cross<std::int64_t, 20>()};
static constexpr auto in_u32 {sn::ce::cross<std::uint32_t, 20>()};
static constexpr auto in_i32 {sn::ce::cross<std::int32_t, 20>()};

int main()
{
    auto bad {0};
    bad += sn::ce::compare<u64, checked_mul_op, in_u64>("checked_mul(u64)");
    bad += sn::ce::compare<sat_i64, mul_op, in_i64>("sat_i64 *");
    bad += sn::ce::compare<i64, overflowing_sub_op, in_i64>("overflowing_sub(i64)");
    bad += sn::ce::compare<u32, mul_op, in_u32>("u32 * (throwing: error vs error)");
    bad += sn::ce::compare<basic_i32<sn::recording_handler>, add_op, in_i32>("basic_i32<recording_handler> +");
    std::printf("CONSTEXPR-KIT: %d disagreement(s)\n", bad);
    return bad == 0 ? 0 : 1;
}
