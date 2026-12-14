// H8: exception type and message on every error input at the mul / add / sub / div frontiers
// of the default u128 / i128 operators (the L02-F1 sweep ran the throwing forms on 1 in 4).
#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>

using namespace boost::safe_numbers;
namespace so = sn::oracle;

static long cases {0};
static long errors_seen {0};
static long violations {0};

template <class T, class F>
void one(const char* tname, const char* opname, const so::op o, const so::big& a, const so::big& b, F&& f)
{
    constexpr auto t {so::int_type_of<T>()};
    const so::big lo {so::min_of<so::big>(t)};
    const so::big hi {so::max_of<so::big>(t)};
    if (a < lo || a > hi || b < lo || b > hi)
    {
        return;
    }
    ++cases;
    const auto x {so::expect(t, so::policy::throw_exception, o, a, b)};
    const auto pa {sn::opaque(so::from_z<T>(a))};
    const auto pb {sn::opaque(so::from_z<T>(b))};
    const auto ob {so::observe([&] { return f(pa, pb); })};
    if (x.form == so::outcome::throws)
    {
        ++errors_seen;
    }
    auto e {so::check(x, ob)};
    if (e.empty())
    {
        e = so::check_message(t, o, x, ob);
    }
    if (!e.empty())
    {
        ++violations;
        if (violations <= 40)
        {
            std::printf("VIOLATION: %s %s a=%s b=%s: %s\n", tname, opname, a.str().c_str(), b.str().c_str(), e.c_str());
        }
    }
}

template <class T>
void run(const char* tname, const long n, const unsigned seed)
{
    constexpr auto t {so::int_type_of<T>()};
    const so::big lo {so::min_of<so::big>(t)};
    const so::big hi {so::max_of<so::big>(t)};
    std::mt19937_64 gen {seed};
    const auto rnd_bits = [&](const int bits)
    {
        so::big v {0};
        for (int i {0}; i < bits; i += 64)
        {
            v = (v << 64) | so::big {gen()};
        }
        return so::big {v & ((so::big {1} << bits) - 1)};
    };
    for (long i {0}; i < n; ++i)
    {
        const int bits {1 + static_cast<int>(gen() % 127)};
        so::big b {rnd_bits(bits) | (so::big {1} << (bits - 1))};
        for (int sb {0}; sb < (t.is_signed ? 2 : 1); ++sb)
        {
            for (int sa {0}; sa < (t.is_signed ? 2 : 1); ++sa)
            {
                const so::big bb {sb == 1 ? so::big {-b} : b};
                const bool neg_result {sa != sb};
                const so::big m {neg_result ? so::big {-lo} : hi};
                const so::big q {m / b};
                for (int d {-1}; d <= 2; ++d)
                {
                    const so::big mag {q + d};
                    if (mag < 0)
                    {
                        continue;
                    }
                    const so::big aa {sa == 1 ? so::big {-mag} : mag};
                    one<T>(tname, "mul", so::op::mul, aa, bb, [](const T p, const T r) { return p * r; });
                    one<T>(tname, "mul(swapped)", so::op::mul, bb, aa, [](const T p, const T r) { return p * r; });
                }
                // add / sub frontier for the same b
                for (int d {-1}; d <= 2; ++d)
                {
                    one<T>(tname, "add", so::op::add, so::big {hi - b + d}, b, [](const T p, const T r) { return p + r; });
                    one<T>(tname, "sub", so::op::sub, so::big {lo + b - d}, b, [](const T p, const T r) { return p - r; });
                    if (t.is_signed)
                    {
                        one<T>(tname, "add", so::op::add, so::big {lo + b - d}, so::big {-b}, [](const T p, const T r) { return p + r; });
                        one<T>(tname, "sub", so::op::sub, so::big {hi - b + d}, so::big {-b}, [](const T p, const T r) { return p - r; });
                    }
                }
                one<T>(tname, "div", so::op::div, bb, so::big {0}, [](const T p, const T r) { return p / r; });
                one<T>(tname, "mod", so::op::mod, bb, so::big {0}, [](const T p, const T r) { return p % r; });
                if (t.is_signed)
                {
                    one<T>(tname, "div", so::op::div, lo, so::big {sa == 1 ? -1 : 1}, [](const T p, const T r) { return p / r; });
                    one<T>(tname, "mod", so::op::mod, lo, so::big {sa == 1 ? -1 : 1}, [](const T p, const T r) { return p % r; });
                }
            }
        }
    }
}

int main(int argc, char** argv)
{
    const long n {argc > 1 ? std::atol(argv[1]) : 20000};
    const unsigned seed {argc > 2 ? static_cast<unsigned>(std::atol(argv[2])) : 7U};
    run<u128>("u128", n, seed);
    run<i128>("i128", n, seed + 1);
    std::printf("cases=%ld error-inputs=%ld violations=%ld\n", cases, errors_seen, violations);
    return violations != 0 ? 1 : 0;
}
