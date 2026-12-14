// Probe: lround family on finite input around and beyond the i64 range.
#include <boost/safe_numbers/cmath.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <exception>
#include <typeinfo>

using namespace boost::safe_numbers;

template <class T, class F>
void probe(const char* name, F f, typename T::basis_type v)
{
    const T x {sn::opaque(v)};
    try
    {
        const auto r {f(x)};
        std::printf("%-8s(%a = %.20g) -> %lld\n", name, static_cast<double>(v), static_cast<double>(v),
                    static_cast<long long>(static_cast<std::int64_t>(r)));
    }
    catch (const std::exception& e)
    {
        std::printf("%-8s(%a) threw %s: %s\n", name, static_cast<double>(v), typeid(e).name(), e.what());
    }
}

int main()
{
    const double dv[] {0x1p63 - 1024, 0x1p63, 0x1p63 + 2048, 1e30, 1.7976931348623157e308, -0x1p63, -0x1p63 - 2048, -1e30, 0x1p62, 2.5, -2.5, 0x1.fffffffffffffp52};
    for (const auto v : dv)
    {
        probe<f64>("lround", [](f64 x) { return lround(x); }, v);
        probe<f64>("llround", [](f64 x) { return llround(x); }, v);
        probe<f64>("lrint", [](f64 x) { return lrint(x); }, v);
        probe<f64>("llrint", [](f64 x) { return llrint(x); }, v);
    }
    const float fv[] {0x1p63f - 0x1p39f, 0x1p63f, 1e30f, 3.4028234e38f, -0x1p63f, -0x1p63f - 0x1p40f, -1e30f};
    for (const auto v : fv)
    {
        probe<f32>("lround", [](f32 x) { return lround(x); }, v);
        probe<f32>("llround", [](f32 x) { return llround(x); }, v);
        probe<f32>("lrint", [](f32 x) { return lrint(x); }, v);
        probe<f32>("llrint", [](f32 x) { return llrint(x); }, v);
    }
    probe<sat_f64>("lround", [](sat_f64 x) { return lround(x); }, 1e30);
    return 0;
}
