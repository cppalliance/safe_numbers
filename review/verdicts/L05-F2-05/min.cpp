// L05-F2-05 minimized: abs_diff, div_ceil and next_multiple_of end in std::terminate where the
// type's own operator delivers a catchable exception. No harness headers.
//
// Each call runs in a forked child whose exit code says how the call ended. A terminate handler
// reports std::terminate directly and names the exception in flight. Operands are read from
// volatile objects so nothing is constant folded. Returns 1 on a violation, 0 otherwise.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <sys/wait.h>
#include <unistd.h>

using namespace boost::safe_numbers;

namespace
{

struct handler_error : std::runtime_error
{
    using std::runtime_error::runtime_error;
};

// A user handler that reports every failure by throwing (policies.adoc:167)
struct throwing_handler
{
    template <typename T>
    [[noreturn]] auto on_error(error_kind, T, const char* msg) const -> T
    {
        throw handler_error {msg};
    }
};

// How a call ended. The values are child exit codes.
enum outcome : int
{
    returned = 10,
    caught_overflow = 11,
    caught_underflow = 12,
    caught_domain = 13,
    caught_handler = 14,
    caught_other = 15,
    terminate_overflow = 21,
    terminate_underflow = 22,
    terminate_domain = 23,
    terminate_handler = 24,
    terminate_other = 25,
    terminate_no_exception = 26,
    probe_failed = 99
};

auto name_of(const int o) -> const char*
{
    switch (o)
    {
        case returned: return "returned a value";
        case caught_overflow: return "std::overflow_error at the caller";
        case caught_underflow: return "std::underflow_error at the caller";
        case caught_domain: return "std::domain_error at the caller";
        case caught_handler: return "handler_error at the caller";
        case caught_other: return "another exception at the caller";
        case terminate_overflow: return "std::terminate (std::overflow_error in flight)";
        case terminate_underflow: return "std::terminate (std::underflow_error in flight)";
        case terminate_domain: return "std::terminate (std::domain_error in flight)";
        case terminate_handler: return "std::terminate (handler_error in flight)";
        case terminate_other: return "std::terminate (another exception in flight)";
        case terminate_no_exception: return "std::terminate (no exception in flight)";
        default: return "probe failed";
    }
}

// Classifies the exception being handled; base is 10 for a catch at the caller, 20 for terminate
[[noreturn]] void exit_with_current_exception(const int base)
{
    try
    {
        throw;
    }
    catch (const handler_error&)
    {
        _exit(base + 4);
    }
    catch (const std::overflow_error&)
    {
        _exit(base + 1);
    }
    catch (const std::underflow_error&)
    {
        _exit(base + 2);
    }
    catch (const std::domain_error&)
    {
        _exit(base + 3);
    }
    catch (...)
    {
        _exit(base + 5);
    }
}

[[noreturn]] void on_terminate()
{
    if (std::current_exception() == nullptr)
    {
        _exit(terminate_no_exception);
    }
    exit_with_current_exception(20);
}

template <typename F>
auto run(F f) -> int
{
    std::fflush(nullptr);
    const auto pid {fork()};
    if (pid < 0)
    {
        return probe_failed;
    }
    if (pid == 0)
    {
        std::set_terminate(on_terminate);
        try
        {
            f();
        }
        catch (...)
        {
            exit_with_current_exception(10);
        }
        _exit(returned);
    }
    int status {0};
    if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
    {
        return probe_failed;
    }
    return WEXITSTATUS(status);
}

int g_violations {0};

template <typename F>
void expect(const char* what, const int want, F f)
{
    const auto got {run(f)};
    const auto ok {got == want};
    std::printf("%s %s: expected %s, got %s\n", ok ? "ok:" : "VIOLATION:", what, name_of(want), name_of(got));
    if (!ok)
    {
        ++g_violations;
    }
}

// Runtime operands the optimizer cannot see
volatile std::int8_t v_i8_127 {127};
volatile std::int8_t v_i8_m128 {-128};
volatile std::int8_t v_i8_100 {100};
volatile std::int8_t v_i8_m27 {-27};
volatile std::uint8_t v_u8_255 {255};
volatile std::uint8_t v_u8_250 {250};
volatile std::uint8_t v_u8_4 {4};
volatile std::uint8_t v_u8_2 {2};
volatile std::uint32_t v_u32_10 {10};
volatile std::uint32_t v_u32_3 {3};
volatile std::uint32_t v_u32_0 {0};

template <typename T, typename V>
auto make(V& v) -> T
{
    const auto raw {static_cast<V>(v)};
    return T {raw};
}

[[noreturn]] void wrong_value()
{
    _exit(probe_failed);
}

} // namespace

int main()
{
    using h_i8 = basic_i8<throwing_handler>;
    using h_u32 = basic_u32<throwing_handler>;
    using s8 = std::int8_t;
    using b8 = std::uint8_t;
    using b32 = std::uint32_t;

    // Controls: valid operands return the exact value
    expect("control abs_diff(i8{100}, i8{-27}) == 127", returned, []
    {
        if (abs_diff(make<i8, const volatile s8>(v_i8_100), make<i8, const volatile s8>(v_i8_m27)) != i8 {s8 {127}})
        {
            wrong_value();
        }
    });
    expect("control div_ceil(u32{10}, u32{3}) == 4", returned, []
    {
        if (div_ceil(make<u32, const volatile b32>(v_u32_10), make<u32, const volatile b32>(v_u32_3)) != u32 {b32 {4}})
        {
            wrong_value();
        }
    });
    expect("control next_multiple_of(u8{250}, u8{4}) == 252", returned, []
    {
        if (next_multiple_of(make<u8, const volatile b8>(v_u8_250), make<u8, const volatile b8>(v_u8_4)) != u8 {b8 {252}})
        {
            wrong_value();
        }
    });
    expect("control abs_diff(sat_i8{127}, sat_i8{-128}) == 127", returned, []
    {
        if (abs_diff(make<sat_i8, const volatile s8>(v_i8_127), make<sat_i8, const volatile s8>(v_i8_m128)) != sat_i8 {s8 {127}})
        {
            wrong_value();
        }
    });

    // Controls: the inner operators deliver these exceptions to the caller
    expect("control i8{127} - i8{-128}", caught_overflow, []
    {
        static_cast<void>(make<i8, const volatile s8>(v_i8_127) - make<i8, const volatile s8>(v_i8_m128));
    });
    expect("control u32{10} / u32{0}", caught_domain, []
    {
        static_cast<void>(make<u32, const volatile b32>(v_u32_10) / make<u32, const volatile b32>(v_u32_0));
    });
    expect("control sat_u32{10} / sat_u32{0}", caught_domain, []
    {
        static_cast<void>(make<sat_u32, const volatile b32>(v_u32_10) / make<sat_u32, const volatile b32>(v_u32_0));
    });
    expect("control basic_i8<throwing_handler>{127} - {-128}", caught_handler, []
    {
        static_cast<void>(make<h_i8, const volatile s8>(v_i8_127) - make<h_i8, const volatile s8>(v_i8_m128));
    });
    expect("control u8{128} * u8{2}", caught_overflow, []
    {
        static_cast<void>(u8 {b8 {128}} * make<u8, const volatile b8>(v_u8_2));
    });

    // 1. |127 - (-128)| = 255 > 127
    expect("abs_diff(i8{127}, i8{-128})", caught_overflow, []
    {
        static_cast<void>(abs_diff(make<i8, const volatile s8>(v_i8_127), make<i8, const volatile s8>(v_i8_m128)));
    });
    // 2. the same with a handler that throws
    expect("abs_diff(basic_i8<throwing_handler>{127}, {-128})", caught_handler, []
    {
        static_cast<void>(abs_diff(make<h_i8, const volatile s8>(v_i8_127), make<h_i8, const volatile s8>(v_i8_m128)));
    });
    // 3. zero divisor, default type
    expect("div_ceil(u32{10}, u32{0})", caught_domain, []
    {
        static_cast<void>(div_ceil(make<u32, const volatile b32>(v_u32_10), make<u32, const volatile b32>(v_u32_0)));
    });
    // 4. zero divisor, saturating type
    expect("div_ceil(sat_u32{10}, sat_u32{0})", caught_domain, []
    {
        static_cast<void>(div_ceil(make<sat_u32, const volatile b32>(v_u32_10), make<sat_u32, const volatile b32>(v_u32_0)));
    });
    // 5. zero divisor, handler that throws
    expect("div_ceil(basic_u32<throwing_handler>{10}, {0})", caught_handler, []
    {
        static_cast<void>(div_ceil(make<h_u32, const volatile b32>(v_u32_10), make<h_u32, const volatile b32>(v_u32_0)));
    });
    // 6. ceil(255 / 2) * 2 = 256 > 255
    expect("next_multiple_of(u8{255}, u8{2})", caught_overflow, []
    {
        static_cast<void>(next_multiple_of(make<u8, const volatile b8>(v_u8_255), make<u8, const volatile b8>(v_u8_2)));
    });
    // 7. zero divisor, saturating type
    expect("next_multiple_of(sat_u32{10}, sat_u32{0})", caught_domain, []
    {
        static_cast<void>(next_multiple_of(make<sat_u32, const volatile b32>(v_u32_10), make<sat_u32, const volatile b32>(v_u32_0)));
    });

    std::printf("noexcept(abs_diff(i8, i8)) = %d, noexcept(i8 - i8) = %d\n",
                static_cast<int>(noexcept(abs_diff(i8 {}, i8 {}))), static_cast<int>(noexcept(i8 {} - i8 {})));
    std::printf("noexcept(div_ceil(u32, u32)) = %d, noexcept(u32 / u32) = %d\n",
                static_cast<int>(noexcept(div_ceil(u32 {}, u32 {}))), static_cast<int>(noexcept(u32 {} / u32 {})));
    std::printf("noexcept(next_multiple_of(u8, u8)) = %d, noexcept(u8 * u8) = %d\n",
                static_cast<int>(noexcept(next_multiple_of(u8 {}, u8 {}))), static_cast<int>(noexcept(u8 {} * u8 {})));

    return g_violations != 0 ? 1 : 0;
}
