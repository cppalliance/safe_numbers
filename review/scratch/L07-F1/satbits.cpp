// sat_fN operators vs the value component of overflowing_* and vs the bare operation,
// compared on all bits (NaN sign and payload included), C.FLOAT.SAT.1.
#include <boost/safe_numbers/floats.hpp>
#include "oracle/edge_values.hpp"
#include "oracle/float_oracle.hpp"
#include "oracle/opaque.hpp"
#include <bit>
#include <cstdio>
#include <random>
#include <vector>

using namespace boost::safe_numbers;
namespace fp = sn::fp;

template <class S, class T>
int run(const char* name)
{
    using F = typename S::basis_type;
    using U = fp::bits_t<F>;
    std::vector<U> v;
    for (const auto b : sn::edges::float_edges<F>) { v.push_back(b); }
    std::mt19937_64 g {4};
    for (int i {0}; i < 300; ++i) { v.push_back(static_cast<U>(g())); }
    for (int i {0}; i < 60; ++i) { v.push_back(static_cast<U>(g()) | fp::layout<F>::exp); }   // NaNs with random payloads
    long long n {0}, ne_ovf {0}, ne_bare {0}, ne_non_nan {0};
    for (const U ab : v)
    {
        for (const U bb : v)
        {
            const F a {sn::opaque(fp::from_bits<F>(ab))};
            const F b {sn::opaque(fp::from_bits<F>(bb))};
            const S sa {a}, sb {b};
            const T ta {a}, tb {b};
            const U s[4] {fp::bits_of(static_cast<F>(sa + sb)), fp::bits_of(static_cast<F>(sa - sb)), fp::bits_of(static_cast<F>(sa * sb)), fp::bits_of(static_cast<F>(sa / sb))};
            const U o[4] {fp::bits_of(static_cast<F>(overflowing_add(ta, tb).first)), fp::bits_of(static_cast<F>(overflowing_sub(ta, tb).first)),
                          fp::bits_of(static_cast<F>(overflowing_mul(ta, tb).first)), fp::bits_of(static_cast<F>(overflowing_div(ta, tb).first))};
            const U so[4] {fp::bits_of(static_cast<F>(overflowing_add(sa, sb).first)), fp::bits_of(static_cast<F>(overflowing_sub(sa, sb).first)),
                           fp::bits_of(static_cast<F>(overflowing_mul(sa, sb).first)), fp::bits_of(static_cast<F>(overflowing_div(sa, sb).first))};
            const fp::fop ops[4] {fp::fop::add, fp::fop::sub, fp::fop::mul, fp::fop::div};
            for (int k {0}; k < 4; ++k)
            {
                ++n;
                const U bare {fp::bits_of(fp::native<F>(ops[k], ab, bb))};
                if (s[k] != o[k] || s[k] != so[k]) { ++ne_ovf; if (!fp::is_nan<F>(s[k]) || !fp::is_nan<F>(o[k])) { ++ne_non_nan; } }
                if (s[k] != bare) { ++ne_bare; if (!fp::is_nan<F>(s[k]) || !fp::is_nan<F>(bare)) { ++ne_non_nan; } }
            }
        }
    }
    std::printf("%s: %lld cases; sat != overflowing value: %lld; sat != bare: %lld; of these with a non-NaN side: %lld\n", name, n, ne_ovf, ne_bare, ne_non_nan);
    return ne_non_nan != 0;
}

int main()
{
    int bad {0};
    bad |= run<sat_f32, f32>("f32");
    bad |= run<sat_f64, f64>("f64");
    return bad;
}
