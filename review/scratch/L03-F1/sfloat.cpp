// Scalar signed -> floating target: is the range test UB? (off-framing, C.CONV.TARGETS.1 (c))
#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;
using boost::int128::int128;

template <class S, class F>
void run(const char* sn_, const char* fn, long long v)
{
    try
    {
        const S x {sn::opaque(static_cast<typename S::basis_type>(v))};
        const F r {static_cast<F>(x)};
        std::printf("static_cast<%s>(%s{%lld}) = %.17Lg\n", fn, sn_, v, static_cast<long double>(r));
    }
    catch (const std::exception& e)
    {
        std::printf("static_cast<%s>(%s{%lld}) throws %s\n", fn, sn_, v, e.what());
    }
    std::fflush(stdout);
}

int main()
{
    std::printf("constant: i64->float %d, i64->double %d, i32->float %d, i16->float %d, i128->float %d, i128->double %d, i128->long double %d, i64->long double %d\n",
                static_cast<int>(SN_IS_CONSTANT(static_cast<float>(i64 {5}))), static_cast<int>(SN_IS_CONSTANT(static_cast<double>(i64 {5}))),
                static_cast<int>(SN_IS_CONSTANT(static_cast<float>(i32 {5}))), static_cast<int>(SN_IS_CONSTANT(static_cast<float>(i16 {5}))),
                static_cast<int>(SN_IS_CONSTANT(static_cast<float>(i128 {int128 {5}}))), static_cast<int>(SN_IS_CONSTANT(static_cast<double>(i128 {int128 {5}}))),
                static_cast<int>(SN_IS_CONSTANT(static_cast<long double>(i128 {int128 {5}}))), static_cast<int>(SN_IS_CONSTANT(static_cast<long double>(i64 {5}))));
    std::fflush(stdout);
    run<i128, double>("i128", "double", 5);
    run<i128, double>("i128", "double", -1);
    run<i128, float>("i128", "float", 5);
    run<i64, double>("i64", "double", 5);
    run<i32, float>("i32", "float", 5);
    run<i64, float>("i64", "float", -1);
    run<i64, float>("i64", "float", 5);
    return 0;
}
