#include <boost/safe_numbers/cmath.hpp>
#include <cstdio>
#include <cstdint>
#include <exception>
#include <climits>
using namespace boost::safe_numbers;
template <class F> void run(const char* n, F f, double v)
{
    volatile double vv {v};
    try { const i64 r {f(f64{vv})}; std::printf("%-8s(%.17g) -> %lld\n", n, v, static_cast<long long>(static_cast<std::int64_t>(r))); }
    catch (const std::exception& e) { std::printf("%-8s(%.17g) threw %s\n", n, v, e.what()); }
}
int main()
{
    std::printf("sizeof(long)=%zu\n", sizeof(long));
    for (double v : {2147483647.0, 2147483648.0, 3e9, -2147483648.0, -2147483649.0, -3e9, 1e15})
    {
        run("lround", [](f64 x) { return lround(x); }, v);
        run("lrint", [](f64 x) { return lrint(x); }, v);
        run("llround", [](f64 x) { return llround(x); }, v);
        run("llrint", [](f64 x) { return llrint(x); }, v);
    }
}
