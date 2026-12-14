// L03-F1-04: bounded_float accepts constructor arguments that are not its basis type.
//
// f32 and f64 delete every constructor whose argument is not the exact basis type
// (C.API.FLOATCTOR.1). bounded_float has a by-value underlying-type constructor and no such
// catch-all, so a double, long double, integer or bool argument is converted in the call.
// An argument whose own value lies outside [Min, Max] is then accepted when the converted
// value lies inside (C.BOUNDED.CTOR.1: "throws std::domain_error when the value is below Min or
// above Max").
//
// A row conforms when the construction does not compile or throws std::domain_error.

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;

namespace
{

int violations {0};

template <class B, class A>
concept constructible_with = requires(A a) { B(a); };

// Every argument passed to row() has a value outside the domain of B (see main).
template <class B, class A>
void row(const char* text, const char* why, const A arg)
{
    if constexpr (!constructible_with<B, A>)
    {
        std::printf("ok: %s does not compile\n", text);
    }
    else
    {
        using underlying = typename B::basis_type::basis_type;
        try
        {
            // Parentheses: the same call a user writes with a variable of type A
            const B b(sn::opaque(arg));
            const auto held {static_cast<underlying>(b)};
            ++violations;
            std::printf("VIOLATION: %s is accepted with no exception and holds %a (sign bit %d); %s\n",
                        text, static_cast<double>(held), static_cast<int>(std::signbit(held)), why);
        }
        catch (const std::domain_error&)
        {
            std::printf("ok: %s throws std::domain_error\n", text);
        }
    }
}

} // namespace

int main()
{
    using bf01 = bounded_float<0.0f, 1.0f>;
    using bd01 = bounded_float<0.0, 1.0>;

    // Controls
    if (std::is_constructible_v<f32, double> || std::is_constructible_v<f64, float> || std::is_constructible_v<f32, int>)
    {
        std::printf("setup problem: f32 / f64 accept a non-basis argument\n");
        return 2;
    }
    auto controls_ok {true};
    try
    {
        const bd01 b(sn::opaque(1.0000000001));
        static_cast<void>(b);
        controls_ok = false;
    }
    catch (const std::domain_error&)
    {
    }
    try
    {
        const bf01 b(sn::opaque(1.5f));
        static_cast<void>(b);
        controls_ok = false;
    }
    catch (const std::domain_error&)
    {
    }
    if (!controls_ok || static_cast<float>(bf01(sn::opaque(0.75f))) != 0.75f)
    {
        std::printf("setup problem: a basis-type control did not behave as documented\n");
        return 2;
    }

    // double into a float-based bounded_float
    row<bf01, double>("bounded_float<0.0f, 1.0f>(double 1.0000000001)", "the argument is above Max = 1", 1.0000000001);
    row<bf01, double>("bounded_float<0.0f, 1.0f>(double -1e-50)", "the argument is below Min = 0", -1e-50);

    // integers into bounded_float: 2^24 + 1 and 2^53 + 1 are not representable in the basis
    row<bounded_float<0.0f, 16777216.0f>, int>("bounded_float<0.0f, 16777216.0f>(int 16777217)",
                                               "the argument is above Max = 16777216", 16777217);
    row<bounded_float<0.0, 9007199254740992.0>, long long>("bounded_float<0.0, 9007199254740992.0>(long long 9007199254740993)",
                                                           "the argument is above Max = 9007199254740992", 9007199254740993LL);

    if (violations != 0)
    {
        std::printf("%d violations\n", violations);
        return 1;
    }

    std::printf("ok\n");
    return 0;
}
