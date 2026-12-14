// Observation side: run a callable against the library and capture what it did.
//
//   auto ob {sn::oracle::observe([&] { return a + b; })};
//   ob.form    value | value_flag | engaged | nullopt | threw | returned_void
//   ob.value   exact value (cpp_int) of a returned safe type, pair.first or optional value
//   ob.exc_type, ob.what   for a thrown exception ("std::overflow_error", what())
//
//   observe_handler(f)  also attaches the sn::recording_handler record (calls, kind, fallback, msg)
//   check(expectation, observation)          "" when they agree, else a description
//   check_message(t, o, expectation, observation)  same for the message channel only
//
// Needs exceptions. Under gcc-noexcept use exit_probe.hpp instead.

#ifndef SN_HARNESS_OBSERVE_HPP
#define SN_HARNESS_OBSERVE_HPP

#if !defined(__cpp_exceptions) && !defined(__EXCEPTIONS)
#error "observe.hpp needs exceptions; under gcc-noexcept use oracle/exit_probe.hpp"
#endif

#include "oracle/adapt.hpp"
#include "oracle/float_oracle.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdint>
#include <cstdio>
#include <exception>
#include <new>
#include <optional>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <utility>

namespace sn::oracle
{

enum class seen
{
    value,
    value_flag,
    engaged,
    nullopt,
    threw,
    returned_void
};

struct observation
{
    seen form {seen::returned_void};
    big value {};          // integer results
    bool is_float {false}; // float results: value is in fbits instead
    std::uint64_t fbits {0};
    bool flag {false};
    std::string exc_type {};
    std::string what {};
    int handler_calls {0}; // filled by observe_handler
    kind handler_kind {kind::none};
    std::string handler_kind_name {}; // "overflow" ... "nan_operation", "invalid_operation"
    big handler_fallback {};
    std::uint64_t handler_fbits {0}; // float fallback bits
    std::string handler_msg {};
};

namespace detail
{

template <class>
inline constexpr bool is_pair_v = false;
template <class A, class B>
inline constexpr bool is_pair_v<std::pair<A, B>> = true;

template <class>
inline constexpr bool is_optional_v = false;
template <class A>
inline constexpr bool is_optional_v<std::optional<A>> = true;

template <class V>
inline constexpr bool is_float_safe_v = false;
template <class V>
    requires requires { typename V::basis_type; }
inline constexpr bool is_float_safe_v<V> = std::is_floating_point_v<typename V::basis_type>;

// Exact value of v into ob: integers as cpp_int, floats as bits.
template <class V>
void put(observation& ob, const V& v)
{
    if constexpr (is_float_safe_v<V>)
    {
        using F = typename V::basis_type;
        ob.is_float = true;
        ob.fbits = sn::fp::bits_of(static_cast<F>(v));
    }
    else if constexpr (std::is_floating_point_v<V>)
    {
        ob.is_float = true;
        ob.fbits = sn::fp::bits_of(v);
    }
    else
    {
        ob.value = to_z(v);
    }
}

template <class R>
void fill(observation& ob, const R& r)
{
    if constexpr (is_pair_v<R>)
    {
        ob.form = seen::value_flag;
        put(ob, r.first);
        ob.flag = r.second;
    }
    else if constexpr (is_optional_v<R>)
    {
        ob.form = r.has_value() ? seen::engaged : seen::nullopt;
        if (r.has_value())
        {
            put(ob, *r);
        }
    }
    else
    {
        ob.form = seen::value;
        put(ob, r);
    }
}

inline kind kind_from(const boost::safe_numbers::error_kind k)
{
    switch (k)
    {
        case boost::safe_numbers::error_kind::overflow:
            return kind::overflow;
        case boost::safe_numbers::error_kind::underflow:
            return kind::underflow;
        case boost::safe_numbers::error_kind::divide_by_zero:
            return kind::divide_by_zero;
        default:
            return kind::none; // float-only kinds never reach the int oracle
    }
}

inline const char* kind_name(const boost::safe_numbers::error_kind k)
{
    switch (k)
    {
        case boost::safe_numbers::error_kind::overflow:
            return "overflow";
        case boost::safe_numbers::error_kind::underflow:
            return "underflow";
        case boost::safe_numbers::error_kind::divide_by_zero:
            return "divide_by_zero";
        case boost::safe_numbers::error_kind::invalid_operation:
            return "invalid_operation";
        case boost::safe_numbers::error_kind::nan_operation:
            return "nan_operation";
    }
    return "?";
}

} // namespace detail

// Runs f() and records its result or the exception it throws (most derived standard type first).
template <class F>
observation observe(F&& f)
{
    observation ob {};
    try
    {
        if constexpr (std::is_void_v<decltype(f())>)
        {
            f();
        }
        else
        {
            detail::fill(ob, f());
        }
    }
    catch (const std::overflow_error& e)
    {
        ob.form = seen::threw;
        ob.exc_type = "std::overflow_error";
        ob.what = e.what();
    }
    catch (const std::underflow_error& e)
    {
        ob.form = seen::threw;
        ob.exc_type = "std::underflow_error";
        ob.what = e.what();
    }
    catch (const std::range_error& e)
    {
        ob.form = seen::threw;
        ob.exc_type = "std::range_error";
        ob.what = e.what();
    }
    catch (const std::domain_error& e)
    {
        ob.form = seen::threw;
        ob.exc_type = "std::domain_error";
        ob.what = e.what();
    }
    catch (const std::invalid_argument& e)
    {
        ob.form = seen::threw;
        ob.exc_type = "std::invalid_argument";
        ob.what = e.what();
    }
    catch (const std::out_of_range& e)
    {
        ob.form = seen::threw;
        ob.exc_type = "std::out_of_range";
        ob.what = e.what();
    }
    catch (const std::exception& e)
    {
        ob.form = seen::threw;
        ob.exc_type = typeid(e).name();
        ob.what = e.what();
    }
    catch (...)
    {
        ob.form = seen::threw;
        ob.exc_type = "unknown";
    }
    return ob;
}

// observe() for a basic_*<sn::recording_handler> operation; BasisType is the handler's T.
template <class BasisType, class F>
observation observe_handler(F&& f)
{
    reset_record();
    auto ob {observe(static_cast<F&&>(f))};
    ob.handler_calls = record().calls;
    if (ob.handler_calls > 0)
    {
        ob.handler_kind = detail::kind_from(record().last.kind);
        ob.handler_kind_name = detail::kind_name(record().last.kind);
        if constexpr (std::is_floating_point_v<BasisType>)
        {
            ob.handler_fbits = sn::fp::bits_of(last_fallback<BasisType>());
        }
        else
        {
            ob.handler_fallback = to_z(last_fallback<BasisType>());
        }
        ob.handler_msg = record().last.msg != nullptr ? record().last.msg : "";
    }
    return ob;
}

inline std::string hex_bits(const std::uint64_t b)
{
    char buf[32];
    std::snprintf(buf, sizeof(buf), "bits 0x%llx", static_cast<unsigned long long>(b));
    return buf;
}

inline std::string describe(const observation& ob)
{
    const auto v {ob.is_float ? hex_bits(ob.fbits) : ob.value.str()};
    switch (ob.form)
    {
        case seen::value:
            return "value " + v;
        case seen::value_flag:
            return "value+flag (" + v + ", " + (ob.flag ? "true" : "false") + ")";
        case seen::engaged:
            return "engaged " + v;
        case seen::nullopt:
            return "nullopt";
        case seen::threw:
            return "threw " + ob.exc_type + " \"" + ob.what + "\"";
        case seen::returned_void:
            return "returned";
    }
    return "?";
}

// "" when the observation satisfies the expectation (value channel: form, value, flag,
// exception type, handler call). Otherwise "expected ...; observed ...".
template <class Z>
std::string check(const expectation<Z>& x, const observation& ob)
{
    auto ok {false};
    const big v {x.value};
    switch (x.form)
    {
        case outcome::value:
            ok = ob.form == seen::value && ob.value == v && ob.handler_calls == 0;
            break;
        case outcome::value_flag:
            ok = ob.form == seen::value_flag && ob.value == v && ob.flag == x.flag;
            break;
        case outcome::engaged:
            ok = ob.form == seen::engaged && ob.value == v;
            break;
        case outcome::nullopt:
            ok = ob.form == seen::nullopt;
            break;
        case outcome::throws:
            ok = ob.form == seen::threw && (x.exception == exc::any || ob.exc_type == to_string(x.exception));
            break;
        case outcome::handler:
            // sn::recording_handler returns the fallback, so the result equals it too.
            ok = ob.form == seen::value && ob.handler_calls == 1 && ob.handler_kind == x.error &&
                 ob.handler_fallback == v && ob.value == v;
            break;
        case outcome::exits:
            return "expectation is exit(EXIT_FAILURE): use oracle/exit_probe.hpp";
        case outcome::ill_formed:
        case outcome::unsupported:
            return std::string {"expectation is "} + to_string(x.form) + ": nothing to run";
    }
    if (ok)
    {
        return "";
    }
    auto obs {describe(ob)};
    if (ob.handler_calls > 0)
    {
        obs += " handler(" + std::string {to_string(ob.handler_kind)} + ", " + ob.handler_fallback.str() + ") x" +
               std::to_string(ob.handler_calls);
    }
    return "expected " + describe(x) + "; observed " + obs;
}

// Message channel: the what() of a throw, or the handler's msg argument.
template <class Z>
std::string check_message(const int_type t, const op o, const expectation<Z>& x, const observation& ob)
{
    const auto want {expected_message(t, o, x.cls)};
    if (want.empty())
    {
        return "";
    }
    if (x.form == outcome::throws && ob.form == seen::threw && ob.what != want)
    {
        return "message: expected \"" + want + "\"; observed \"" + ob.what + "\"";
    }
    if (x.form == outcome::handler && ob.handler_calls > 0 && ob.handler_msg != want)
    {
        return "handler msg: expected \"" + want + "\"; observed \"" + ob.handler_msg + "\"";
    }
    return "";
}

// Float value channel (C.FLOAT.*): p is throw_exception (f32, f64), saturate (sat_f32, sat_f64),
// overflow_tuple (overflowing_*) or handler (basic_f32<sn::recording_handler>).
template <class F>
std::string check_float(const policy p, const sn::fp::evaluation<F>& e, const observation& ob)
{
    namespace fp = sn::fp;
    const auto rb {fp::bits_of(e.r)};
    const auto same {[&](const std::uint64_t b) { return fp::same_value<F>(static_cast<fp::bits_t<F>>(b), rb); }};
    const auto ok_value {ob.form == seen::value && ob.is_float && same(ob.fbits)};
    auto ok {false};
    std::string want {};
    switch (p)
    {
        case policy::throw_exception:
            if (e.cat == fp::category::no_error)
            {
                ok = ok_value;
                want = "value " + hex_bits(rb);
            }
            else
            {
                ok = ob.form == seen::threw && ob.exc_type == fp::expected_exception(e.cat);
                want = std::string {"throws "} + fp::expected_exception(e.cat);
            }
            break;
        case policy::saturate:
            ok = ok_value;
            want = "value " + hex_bits(rb);
            break;
        case policy::overflow_tuple:
            ok = ob.form == seen::value_flag && ob.is_float && same(ob.fbits) && ob.flag == !fp::is_finite<F>(rb);
            want = "value+flag (" + hex_bits(rb) + ", " + (fp::is_finite<F>(rb) ? "false" : "true") + ")";
            break;
        case policy::handler:
            if (e.cat == fp::category::no_error)
            {
                ok = ok_value && ob.handler_calls == 0;
                want = "value " + hex_bits(rb) + ", handler not called";
            }
            else
            {
                ok = ok_value && ob.handler_calls == 1 && ob.handler_kind_name == fp::expected_handler_kind(e.cat) &&
                     same(ob.handler_fbits);
                want = std::string {"handler("} + fp::expected_handler_kind(e.cat) + ", " + hex_bits(rb) + ")";
            }
            break;
        default:
            return "check_float: policy not applicable to floats";
    }
    if (ok)
    {
        return "";
    }
    auto obs {describe(ob)};
    if (ob.handler_calls > 0)
    {
        obs += " handler(" + ob.handler_kind_name + ", " + hex_bits(ob.handler_fbits) + ") x" +
               std::to_string(ob.handler_calls);
    }
    return std::string {"category "} + fp::to_string(e.cat) + ": expected " + want + "; observed " + obs;
}

} // namespace sn::oracle

#endif // SN_HARNESS_OBSERVE_HPP
