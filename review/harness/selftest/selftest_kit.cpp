// Selftest for the constexpr kit: a planted op that behaves differently in constant evaluation
// must be reported, and so must one that throws only at runtime; a consistent op must not be.

#include <boost/safe_numbers.hpp>
#include "constexpr/kit.hpp"
#include <cstdio>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;

struct consistent_op
{
    template <class T>
    static constexpr auto apply(const T a, const T b)
    {
        return checked_add(a, b);
    }
};

// Off by one in constant evaluation when a == 1.
struct planted_value_op
{
    template <class T>
    static constexpr auto apply(const T a, const T b)
    {
        using B = typename T::basis_type;
        if (std::is_constant_evaluated() && static_cast<B>(a) == 1)
        {
            return T {static_cast<B>(static_cast<B>(b) ^ 1)};
        }
        return b;
    }
};

// Throws at runtime only, when a == 2.
struct planted_error_op
{
    template <class T>
    static constexpr auto apply(const T a, const T b)
    {
        using B = typename T::basis_type;
        if (!std::is_constant_evaluated() && static_cast<B>(a) == 2)
        {
            throw std::overflow_error {"planted"};
        }
        return b;
    }
};

static constexpr auto in {sn::ce::cross<std::uint16_t, 12>()};

int main()
{
    const auto ok {sn::ce::compare<u16, consistent_op, in>("consistent")};
    const auto v {sn::ce::compare<u16, planted_value_op, in>("planted value")};
    const auto e {sn::ce::compare<u16, planted_error_op, in>("planted error")};
    const auto pass {ok == 0 && v == 12 && e == 12};
    std::printf("CHECK constexpr-kit-detects-planted-divergence: %s (%d, %d, %d)\n", pass ? "ok" : "FAIL", ok, v, e);
    std::printf("SELFTEST-KIT: %d failure(s)\n", pass ? 0 : 1);
    return pass ? 0 : 1;
}
