// Fuzz target: conversions (C.CONV.UINT.1, C.CONV.SINT.1, C.BOUNDED.CTOR.1, C.BOUNDED.CONV.1,
// C.BOUNDED.CONV.2, C.BOUNDED.INVARIANT.1).
//   * static_cast from every U and S policy form to every builtin of the same signedness:
//     the value when it fits, else std::domain_error, whatever the policy;
//   * bounded_uint / bounded_int construction from the basis type and the underlying builtin:
//     the value inside [Min, Max], else std::domain_error; then narrowing to builtins and
//     conversion to another bounded type.

#include <boost/safe_numbers.hpp>
#include "fuzz/fuzz_common.hpp"
#include "oracle/adapt.hpp"
#include "oracle/observe.hpp"

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

namespace
{

template <class B>
big lo_of()
{
    return big {std::numeric_limits<B>::min()};
}

template <class B>
big hi_of()
{
    return big {std::numeric_limits<B>::max()};
}

// Expected outcome of a checked conversion of v into [lo, hi]: the value, else domain_error.
so::expectation<big> conv_expect(const big& v, const big& lo, const big& hi, const char* clause)
{
    so::expectation<big> x {};
    x.clause = clause;
    if (v < lo || v > hi)
    {
        x.form = so::outcome::throws;
        x.exception = so::exc::domain_error;
    }
    else
    {
        x.value = v;
    }
    return x;
}

template <class T, class B>
void to_builtin(const T x, const big& v, const char* tn, const char* bn, const char* clause)
{
    const auto e {conv_expect(v, lo_of<B>(), hi_of<B>(), clause)};
    const auto err {so::check(e, so::observe([&] { return static_cast<B>(x); }))};
    sn::fuzz::expect_ok(
        clause, err.empty() ? err : std::string {"static_cast<"} + bn + ">(" + tn + "{" + v.str() + "}): " + err);
}

template <class T>
void run_unsigned(sn::fuzz::reader& r, const char* tn)
{
    constexpr auto t {so::int_type_of<T>()};
    const big v {sn::fuzz::pick_int(r, t.bits, false)};
    const auto x {so::from_z<T>(v)};
    const char* c {"C.CONV.UINT.1"};
    switch (r.u8() % 4)
    {
        case 0:
            to_builtin<T, std::uint8_t>(x, v, tn, "uint8_t", c);
            break;
        case 1:
            to_builtin<T, std::uint16_t>(x, v, tn, "uint16_t", c);
            break;
        case 2:
            to_builtin<T, std::uint32_t>(x, v, tn, "uint32_t", c);
            break;
        default:
            to_builtin<T, std::uint64_t>(x, v, tn, "uint64_t", c);
            break;
    }
}

template <class T>
void run_signed(sn::fuzz::reader& r, const char* tn)
{
    constexpr auto t {so::int_type_of<T>()};
    const big v {sn::fuzz::pick_int(r, t.bits, true)};
    const auto x {so::from_z<T>(v)};
    const char* c {"C.CONV.SINT.1"};
    switch (r.u8() % 4)
    {
        case 0:
            to_builtin<T, std::int8_t>(x, v, tn, "int8_t", c);
            break;
        case 1:
            to_builtin<T, std::int16_t>(x, v, tn, "int16_t", c);
            break;
        case 2:
            to_builtin<T, std::int32_t>(x, v, tn, "int32_t", c);
            break;
        default:
            to_builtin<T, std::int64_t>(x, v, tn, "int64_t", c);
            break;
    }
}

// Bounded type Bd with bounds [lo, hi]; Bd2 is another bounded type of the same family.
template <class Bd, class Bd2>
void run_bounded(sn::fuzz::reader& r, const char* tn, const big& lo, const big& hi, const big& lo2, const big& hi2)
{
    using Basis = typename Bd::basis_type;
    using Under = typename Basis::basis_type;
    constexpr auto t {so::int_type_of<Basis>()};
    const big v {sn::fuzz::pick_int(r, t.bits, t.is_signed)};
    const auto where {std::string {tn} + "{" + v.str() + "}"};
    // Construction from the basis type and from the underlying builtin (C.BOUNDED.CTOR.1).
    const auto e {conv_expect(v, lo, hi, "C.BOUNDED.CTOR.1")};
    const auto ob1 {so::observe([&] { return Bd {so::from_z<Basis>(v)}; })};
    const auto ob2 {so::observe([&] { return Bd {static_cast<Under>(so::from_z<Basis>(v))}; })};
    const auto err1 {so::check(e, ob1)};
    const auto err2 {so::check(e, ob2)};
    sn::fuzz::expect_ok("C.BOUNDED.CTOR.1", err1.empty() ? err1 : where + " from basis: " + err1);
    sn::fuzz::expect_ok("C.BOUNDED.CTOR.1", err2.empty() ? err2 : where + " from underlying: " + err2);
    if (v < lo || v > hi)
    {
        return;
    }
    const Bd b {so::from_z<Basis>(v)};
    switch (r.u8() % 3)
    {
        case 0:
            if constexpr (t.is_signed)
            {
                to_builtin<Bd, std::int8_t>(b, v, tn, "int8_t", "C.BOUNDED.CONV.1");
            }
            else
            {
                to_builtin<Bd, std::uint8_t>(b, v, tn, "uint8_t", "C.BOUNDED.CONV.1");
            }
            break;
        case 1:
            if constexpr (t.is_signed)
            {
                to_builtin<Bd, std::int16_t>(b, v, tn, "int16_t", "C.BOUNDED.CONV.1");
            }
            else
            {
                to_builtin<Bd, std::uint16_t>(b, v, tn, "uint16_t", "C.BOUNDED.CONV.1");
            }
            break;
        default:
        {
            // To another bounded type (C.BOUNDED.CONV.2).
            const auto e2 {conv_expect(v, lo2, hi2, "C.BOUNDED.CONV.2")};
            const auto err {so::check(e2, so::observe([&] { return static_cast<Bd2>(b); }))};
            sn::fuzz::expect_ok("C.BOUNDED.CONV.2", err.empty() ? err : where + " to the other bounded type: " + err);
            break;
        }
    }
}

using bu_a = bounded_uint<10U, 200U>;
using bu_b = bounded_uint<100U, 300U>;
using bu_c = bounded_uint<0U, 65535U>;
using bu_d = bounded_uint<70000U, 4000000000U>;
using bi_a = bounded_int<-100, 100>;
using bi_b = bounded_int<-128, 127>;
using bi_c = bounded_int<-1000, 50>;
using bi_d = bounded_int<INT64_MIN, INT64_MAX>;

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, const std::size_t size)
{
    sn::fuzz::reader r {data, size};
    switch (r.u8() % 20)
    {
        case 0:
            run_unsigned<u8>(r, "u8");
            break;
        case 1:
            run_unsigned<u16>(r, "u16");
            break;
        case 2:
            run_unsigned<u32>(r, "u32");
            break;
        case 3:
            run_unsigned<u64>(r, "u64");
            break;
        case 4:
            run_unsigned<u128>(r, "u128");
            break;
        case 5:
            run_unsigned<sat_u64>(r, "sat_u64");
            break;
        case 6:
            run_signed<i8>(r, "i8");
            break;
        case 7:
            run_signed<i16>(r, "i16");
            break;
        case 8:
            run_signed<i32>(r, "i32");
            break;
        case 9:
            run_signed<i64>(r, "i64");
            break;
        case 10:
            run_signed<i128>(r, "i128");
            break;
        case 11:
            run_signed<sat_i32>(r, "sat_i32");
            break;
        case 12:
            run_bounded<bu_a, bu_b>(r, "bounded_uint<10, 200>", 10, 200, 100, 300);
            break;
        case 13:
            run_bounded<bu_b, bu_a>(r, "bounded_uint<100, 300>", 100, 300, 10, 200);
            break;
        case 14:
            run_bounded<bu_c, bu_b>(r, "bounded_uint<0, 65535>", 0, 65535, 100, 300);
            break;
        case 15:
            run_bounded<bu_d, bu_c>(r, "bounded_uint<70000, 4000000000>", 70000, big {4000000000U}, 0, 65535);
            break;
        case 16:
            run_bounded<bi_a, bi_c>(r, "bounded_int<-100, 100>", -100, 100, -1000, 50);
            break;
        case 17:
            run_bounded<bi_b, bi_a>(r, "bounded_int<-128, 127>", -128, 127, -100, 100);
            break;
        case 18:
            run_bounded<bi_c, bi_b>(r, "bounded_int<-1000, 50>", -1000, 50, -128, 127);
            break;
        default:
            run_bounded<bi_d, bi_c>(r, "bounded_int<INT64_MIN, INT64_MAX>", big {INT64_MIN}, big {INT64_MAX}, -1000,
                                    50);
            break;
    }
    return 0;
}
