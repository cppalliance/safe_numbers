// L03-F1-04 validator probe: the wider set of observations in the claim, plus the bounded
// integer types for comparison. Prints facts only; always exits 0.

#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;

using bf01 = bounded_float<0.0f, 1.0f>;
using bd01 = bounded_float<0.0, 1.0>;

template <class B, class A>
concept paren_constructible = requires(A a) { B(a); };

// Constructs B from a runtime value of type A and reports what happened
template <class B, class A>
void show(const char* text, const A value)
{
    volatile A src {value};
    const A arg {src};
    try
    {
        const B b(arg);
        const auto held {static_cast<double>(b)};
        std::printf("%-62s accepted, holds %a (signbit %d)\n", text, held, static_cast<int>(std::signbit(held)));
    }
    catch (const std::domain_error& e)
    {
        std::printf("%-62s std::domain_error: %s\n", text, e.what());
    }
}

int main()
{
    std::printf("is_constructible<f32, double>                  %d\n", static_cast<int>(std::is_constructible_v<f32, double>));
    std::printf("is_constructible<f64, float>                   %d\n", static_cast<int>(std::is_constructible_v<f64, float>));
    std::printf("is_constructible<f32, int>                     %d\n", static_cast<int>(std::is_constructible_v<f32, int>));
    std::printf("is_constructible<f32, bool>                    %d\n", static_cast<int>(std::is_constructible_v<f32, bool>));

    std::printf("is_constructible<bf01, float>                  %d\n", static_cast<int>(std::is_constructible_v<bf01, float>));
    std::printf("is_constructible<bf01, double>                 %d\n", static_cast<int>(std::is_constructible_v<bf01, double>));
    std::printf("is_constructible<bf01, long double>            %d\n", static_cast<int>(std::is_constructible_v<bf01, long double>));
    std::printf("is_constructible<bf01, int>                    %d\n", static_cast<int>(std::is_constructible_v<bf01, int>));
    std::printf("is_constructible<bf01, bool>                   %d\n", static_cast<int>(std::is_constructible_v<bf01, bool>));
    std::printf("is_constructible<bf01, f64>                    %d\n", static_cast<int>(std::is_constructible_v<bf01, f64>));
    std::printf("is_constructible<bd01, double>                 %d\n", static_cast<int>(std::is_constructible_v<bd01, double>));
    std::printf("is_constructible<bd01, float>                  %d\n", static_cast<int>(std::is_constructible_v<bd01, float>));
    std::printf("is_constructible<bd01, long double>            %d\n", static_cast<int>(std::is_constructible_v<bd01, long double>));
    std::printf("is_constructible<bd01, int>                    %d\n", static_cast<int>(std::is_constructible_v<bd01, int>));
    std::printf("is_constructible<bd01, bool>                   %d\n", static_cast<int>(std::is_constructible_v<bd01, bool>));
    std::printf("is_constructible<bd01, f32>                    %d\n", static_cast<int>(std::is_constructible_v<bd01, f32>));
    std::printf("is_convertible<double, bf01> (implicit)        %d\n", static_cast<int>(std::is_convertible_v<double, bf01>));

    // The bounded integer types, for comparison (Q-04 covers these)
    std::printf("requires bounded_uint<0U, 100U>(int)           %d\n", static_cast<int>(paren_constructible<bounded_uint<0U, 100U>, int>));
    std::printf("requires bounded_uint<0U, 100U>(double)        %d\n", static_cast<int>(paren_constructible<bounded_uint<0U, 100U>, double>));
    std::printf("requires bounded_int<-5, 5>(double)            %d\n", static_cast<int>(paren_constructible<bounded_int<-5, 5>, double>));

    show<bf01, double>("bounded_float<0.0f, 1.0f>(double 1.0000000001)", 1.0000000001);
    show<bf01, double>("bounded_float<0.0f, 1.0f>(double -1e-50)", -1e-50);
    show<bf01, double>("bounded_float<0.0f, 1.0f>(double 1.00000006) [> 1 + ulp/2]", 1.00000006);
    show<bf01, double>("bounded_float<0.0f, 1.0f>(double -1e-40) [float denormal]", -1e-40);
    show<bf01, long double>("bounded_float<0.0f, 1.0f>(long double 1.00000001L)", 1.00000001L);
    show<bf01, int>("bounded_float<0.0f, 1.0f>(int 1)", 1);
    show<bf01, int>("bounded_float<0.0f, 1.0f>(int 2)", 2);
    show<bf01, bool>("bounded_float<0.0f, 1.0f>(bool true)", true);
    show<bounded_float<0.0f, 16777216.0f>, int>("bounded_float<0.0f, 16777216.0f>(int 16777217)", 16777217);
    show<bounded_float<0.0f, 16777216.0f>, int>("bounded_float<0.0f, 16777216.0f>(int 16777218)", 16777218);
    show<bounded_float<0.0, 9007199254740992.0>, long long>("bounded_float<0.0, 9007199254740992.0>(long long 2^53 + 1)", 9007199254740993LL);
    show<bounded_float<0.0, 9007199254740992.0>, long long>("bounded_float<0.0, 9007199254740992.0>(long long 2^53 + 2)", 9007199254740994LL);
    show<bd01, double>("bounded_float<0.0, 1.0>(double 1.0000000001) [basis type]", 1.0000000001);
    show<bd01, float>("bounded_float<0.0, 1.0>(float 0.1f) [widening]", 0.1f);

    // Brace form with a constant: not a narrowing conversion for the language when in range
    const bf01 braced {1.0000000001};
    std::printf("%-62s accepted, holds %a\n", "bounded_float<0.0f, 1.0f>{1.0000000001} (brace, constant)", static_cast<double>(static_cast<float>(braced)));

    // Constant evaluation of the same call
    constexpr bf01 ce(1.0000000001);
    std::printf("%-62s accepted, holds %a\n", "constexpr bounded_float<0.0f, 1.0f>(1.0000000001)", static_cast<double>(static_cast<float>(ce)));

    return 0;
}
