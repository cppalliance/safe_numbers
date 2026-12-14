// L05-F2-05: abs_diff, div_ceil and next_multiple_of end the process through std::terminate on
// the default types and on policy forms, where the contract requires the error to reach the
// caller through the type's policy.
//
// Each call runs in a forked child. Expected: the child ends by throwing (an exception leaves the
// call). Observed: the child is killed by SIGABRT (std::terminate inside the noexcept function).
// Controls: calls whose policy defines a value, and calls with valid operands, must return.

#include <boost/safe_numbers.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

namespace
{

// A handler that reports every failure by throwing (policies.adoc:167: "Throwing or terminating
// instead is equally valid").
struct handler_error : std::runtime_error
{
    using std::runtime_error::runtime_error;
};

struct throwing_handler
{
    template <typename T>
    [[noreturn]] auto on_error(error_kind, T, const char* msg) const -> T
    {
        throw handler_error {msg};
    }
};

int g_violations {0};

// the call must leave through an exception whose type name contains want_type
template <typename F>
void must_throw(const char* what, const char* want_type, F f)
{
    const auto r {sn::run_in_child(f)};
    const auto type_ok {r.how == sn::child_end::threw && r.out.find(want_type) != std::string::npos};
    if (!type_ok)
    {
        std::printf("VIOLATION: %s: expected an exception (%s) at the caller, got %s\n", what, want_type, r.describe().c_str());
        ++g_violations;
    }
    else
    {
        std::printf("ok: %s throws %s\n", what, want_type);
    }
}

template <typename F>
void must_return(const char* what, F f)
{
    const auto r {sn::run_in_child(f)};
    if (r.how != sn::child_end::returned)
    {
        std::printf("VIOLATION: control %s: expected a value, got %s\n", what, r.describe().c_str());
        ++g_violations;
    }
}

} // namespace

int main()
{
    using h_i8 = basic_i8<throwing_handler>;
    using h_u32 = basic_u32<throwing_handler>;

    const auto i8_max {sn::opaque(std::int8_t {127})};
    const auto i8_min {sn::opaque(std::int8_t {-128})};
    const auto ten {sn::opaque(std::uint32_t {10})};
    const auto zero {sn::opaque(std::uint32_t {0})};
    const auto u8_max {sn::opaque(std::uint8_t {255})};
    const auto two8 {sn::opaque(std::uint8_t {2})};

    // controls: valid operands, and a policy that defines the value
    must_return("abs_diff(i8{100}, i8{-27}) == 127", [&]
    {
        if (abs_diff(i8 {sn::opaque(std::int8_t {100})}, i8 {sn::opaque(std::int8_t {-27})}) != i8 {std::int8_t {127}})
        {
            std::abort();
        }
    });
    must_return("div_ceil(u32{10}, u32{3}) == 4", [&]
    {
        if (div_ceil(u32 {ten}, u32 {sn::opaque(std::uint32_t {3})}) != u32 {4U})
        {
            std::abort();
        }
    });
    must_return("abs_diff(sat_i8{127}, sat_i8{-128}) == 127 (saturate clamps)", [&]
    {
        if (abs_diff(sat_i8 {i8_max}, sat_i8 {i8_min}) != sat_i8 {std::int8_t {127}})
        {
            std::abort();
        }
    });

    // controls for the probe itself: the bare operators do reach the caller with these exceptions
    must_throw("control: i8{127} - i8{-128}", "std::overflow_error", [&] { static_cast<void>(i8 {i8_max} - i8 {i8_min}); });
    must_throw("control: basic_i8<throwing_handler>{127} - {-128}", "handler_error",
               [&] { static_cast<void>(h_i8 {i8_max} - h_i8 {i8_min}); });
    must_throw("control: sat_u32{10} / sat_u32{0}", "std::domain_error", [&] { static_cast<void>(sat_u32 {ten} / sat_u32 {zero}); });

    // 1. |127 - (-128)| = 255 does not fit i8: C.UTIL.ABSDIFF.1 (a) requires an exception
    must_throw("abs_diff(i8{127}, i8{-128})", "std::", [&] { static_cast<void>(abs_diff(i8 {i8_max}, i8 {i8_min})); });

    // 2. the same on a handler type whose handler throws: the handler's exception is the policy's response
    must_throw("abs_diff(basic_i8<throwing_handler>{127}, {-128})", "handler_error",
               [&] { static_cast<void>(abs_diff(h_i8 {i8_max}, h_i8 {i8_min})); });

    // 3. zero divisor: C.UTIL.DIVCEIL.1 (a) requires an exception
    must_throw("div_ceil(u32{10}, u32{0})", "std::", [&] { static_cast<void>(div_ceil(u32 {ten}, u32 {zero})); });

    // 4. zero divisor on a saturating type: saturate's response to a zero divisor is std::domain_error
    must_throw("div_ceil(sat_u32{10}, sat_u32{0})", "std::domain_error",
               [&] { static_cast<void>(div_ceil(sat_u32 {ten}, sat_u32 {zero})); });

    // 5. zero divisor on a handler type whose handler throws
    must_throw("div_ceil(basic_u32<throwing_handler>{10}, {0})", "handler_error",
               [&] { static_cast<void>(div_ceil(h_u32 {ten}, h_u32 {zero})); });

    // 6. the next multiple of 2 above 255 is 256, which does not fit u8
    must_throw("next_multiple_of(u8{255}, u8{2})", "std::", [&] { static_cast<void>(next_multiple_of(u8 {u8_max}, u8 {two8})); });

    // 7. zero divisor
    must_throw("next_multiple_of(sat_u32{10}, sat_u32{0})", "std::domain_error",
               [&] { static_cast<void>(next_multiple_of(sat_u32 {ten}, sat_u32 {zero})); });

    if (g_violations != 0)
    {
        std::printf("%d violation(s); noexcept(abs_diff(i8, i8)) is %s, noexcept(i8 - i8) is %s\n", g_violations,
                    noexcept(abs_diff(i8 {}, i8 {})) ? "true" : "false", noexcept(i8 {} - i8 {}) ? "true" : "false");
        return 1;
    }
    return 0;
}
