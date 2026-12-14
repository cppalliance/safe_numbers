// Selftest for the independent float classifier (float_oracle.hpp) and check_float.
// Prints one "CHECK <name>: ok|FAIL ..." line per check and exits 0 only if all pass.

#include <boost/safe_numbers.hpp>
#include "oracle/edge_values.hpp"
#include "oracle/float_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <limits>
#include <string>

using namespace boost::safe_numbers;
namespace fp = sn::fp;
using fp::category;
using fp::fop;

static int failures {0};

static void report(const char* name, const bool ok, const std::string& detail = "")
{
    std::printf("CHECK %s: %s%s%s\n", name, ok ? "ok" : "FAIL", detail.empty() ? "" : " ", detail.c_str());
    if (!ok)
    {
        ++failures;
    }
}

constexpr double inf {std::numeric_limits<double>::infinity()};
constexpr double dmax {std::numeric_limits<double>::max()};
const double snan {fp::from_bits<double>(0x7ff0000000000001ULL)};
const double neg_snan {fp::from_bits<double>(0xfff4000000000000ULL)};
const double qnan {fp::from_bits<double>(0x7ff8000000000000ULL)};
const double sub_min {fp::from_bits<double>(1ULL)};

struct known
{
    const char* name;
    fop o;
    double a;
    double b;
    category want;
};

// Hand-classified from C.FLOAT.CLASSIFY.1 (verification.adoc), not from the oracle.
static const known table[] {
    {"-max + -max = -inf is underflow", fop::add, -dmax, -dmax, category::underflow},
    {"max + max = +inf is overflow", fop::add, dmax, dmax, category::overflow},
    {"sNaN + 1 is invalid_op", fop::add, snan, 1.0, category::invalid_op},
    {"1 * -sNaN is invalid_op", fop::mul, 1.0, neg_snan, category::invalid_op},
    {"sNaN + inf is invalid_op (signaling dominates)", fop::add, snan, inf, category::invalid_op},
    {"qNaN + sNaN is invalid_op (signaling dominates)", fop::sub, qnan, snan, category::invalid_op},
    {"qNaN + 1 is nan_op", fop::add, qnan, 1.0, category::nan_op},
    {"1 / 0 is divide_by_zero", fop::div, 1.0, 0.0, category::divide_by_zero},
    {"-1 / -0 is divide_by_zero", fop::div, -1.0, -0.0, category::divide_by_zero},
    {"0 / 0 is invalid_op", fop::div, 0.0, 0.0, category::invalid_op},
    {"inf / inf is invalid_op", fop::div, inf, -inf, category::invalid_op},
    {"inf / 0 is overflow (step 6)", fop::div, inf, 0.0, category::overflow},
    {"-inf / 0 is underflow (step 6)", fop::div, -inf, 0.0, category::underflow},
    {"qNaN / 0 is nan_op", fop::div, qnan, 0.0, category::nan_op},
    {"inf - inf is invalid_op", fop::sub, inf, inf, category::invalid_op},
    {"inf + -inf is invalid_op", fop::add, inf, -inf, category::invalid_op},
    {"inf - -inf is overflow", fop::sub, inf, -inf, category::overflow},
    {"0 * inf is invalid_op", fop::mul, 0.0, inf, category::invalid_op},
    {"-inf * -0 is invalid_op", fop::mul, -inf, -0.0, category::invalid_op},
    {"max * -2 is underflow", fop::mul, dmax, -2.0, category::underflow},
    {"denorm_min * 0.5 is no_error (tininess is not an error)", fop::mul, sub_min, 0.5, category::no_error},
    {"1 / denorm_min is overflow, a subnormal is not zero", fop::div, 1.0, sub_min, category::overflow},
    {"1 + 1 is no_error", fop::add, 1.0, 1.0, category::no_error},
};

// A stand-in classifier that misses -inf: every infinite result is overflow.
static category bad_classify(const fop o, const double a, const double b)
{
    const auto e {fp::evaluate<double>(o, fp::bits_of(a), fp::bits_of(b))};
    return e.cat == category::underflow ? category::overflow : e.cat;
}

static void check_classifier()
{
    auto bad {0};
    auto planted {0};
    std::string first {};
    for (const auto& k : table)
    {
        const auto e {fp::evaluate<double>(k.o, fp::bits_of(k.a), fp::bits_of(k.b))};
        if (e.cat != k.want)
        {
            ++bad;
            if (first.empty())
            {
                first = std::string {k.name} + ": got " + fp::to_string(e.cat);
            }
        }
        if (bad_classify(k.o, k.a, k.b) != k.want)
        {
            ++planted;
        }
    }
    report("float-known-table", bad == 0,
           bad == 0 ? std::to_string(sizeof(table) / sizeof(table[0])) + " cases" : first);
    report("float-neg-inf-is-underflow",
           fp::evaluate<double>(fop::add, fp::bits_of(-dmax), fp::bits_of(-dmax)).cat == category::underflow);
    report("float-snan-is-invalid",
           fp::evaluate<double>(fop::add, fp::bits_of(snan), fp::bits_of(1.0)).cat == category::invalid_op);
    report("float-finite-over-zero-is-div0",
           fp::evaluate<double>(fop::div, fp::bits_of(3.0), fp::bits_of(0.0)).cat == category::divide_by_zero);
    report("float-rejects-planted-classifier", planted >= 1,
           std::to_string(planted) + " known answers missed by the stand-in");
}

// Bit-level signaling detection: every NaN in the edge table must be classified by its quiet bit.
static void check_snan_bits()
{
    auto bad {0};
    for (const auto b : sn::edges::float_edges<float>)
    {
        if (fp::is_nan<float>(b))
        {
            const auto quiet {(b & 0x00400000U) != 0};
            bad += (fp::is_snan<float>(b) == quiet) ? 1 : 0;
        }
    }
    for (const auto b : sn::edges::float_edges<double>)
    {
        if (fp::is_nan<double>(b))
        {
            const auto quiet {(b & 0x0008000000000000ULL) != 0};
            bad += (fp::is_snan<double>(b) == quiet) ? 1 : 0;
        }
    }
    report("float-snan-bit-level", bad == 0 && fp::is_snan<float>(0x7fbfffffU) && !fp::is_snan<float>(0x7fc00000U) &&
                                       fp::is_snan<double>(0xfff0000000000001ULL));
}

// check_float against documented library behavior (floats.adoc examples), on runtime operands.
static void check_library_examples()
{
    namespace so = sn::oracle;
    const f32 big32 {sn::opaque(std::numeric_limits<float>::max())};
    const auto e1 {fp::evaluate<float>(fop::mul, fp::bits_of(std::numeric_limits<float>::max()), fp::bits_of(2.0f))};
    const auto ob1 {so::observe([&] { return big32 * f32 {2.0f}; })};
    report("check-float-f32-overflow",
           so::check_float<float>(so::policy::throw_exception, e1, ob1).empty() &&
               ob1.what == fp::expected_message<float>(fop::mul, e1.cat),
           ob1.what);
    const f32 one {sn::opaque(1.0f)};
    const auto e2 {fp::evaluate<float>(fop::div, fp::bits_of(1.0f), fp::bits_of(0.0f))};
    const auto ob2 {so::observe([&] { return one / f32 {0.0f}; })};
    report("check-float-f32-div0",
           so::check_float<float>(so::policy::throw_exception, e2, ob2).empty() &&
               ob2.what == fp::expected_message<float>(fop::div, e2.cat),
           ob2.what);
    const auto e3 {fp::evaluate<float>(fop::add, fp::bits_of(1.5f), fp::bits_of(2.25f))};
    const auto ob3 {so::observe([&] { return f32 {sn::opaque(1.5f)} + f32 {2.25f}; })};
    report("check-float-f32-value", so::check_float<float>(so::policy::throw_exception, e3, ob3).empty());
    // A wrong observed value must be flagged.
    auto wrong {ob3};
    wrong.fbits ^= 1U;
    report("check-float-flags-wrong-value", !so::check_float<float>(so::policy::throw_exception, e3, wrong).empty());
}

int main()
{
    check_classifier();
    check_snan_bits();
    check_library_examples();
    std::printf("SELFTEST-FLOAT: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
