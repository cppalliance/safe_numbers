// L05-F2-03: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT on Clang, a shared library that
// contains a diagnosed operation links without an error, and the operation then ends the process
// at runtime instead of throwing the documented exception.
//
// One source, two roles (run.sh builds both):
//   -DSN_PLUGIN  the shared library: two functions that run a failing safe-integer operation and
//                catch the documented exception inside the library, returning -1.
//   (default)    the host: loads the library given as argv[1], calls each function in a forked
//                child, and compares with the result of the build without the macro (-1).
// The host returns 0 when both calls return -1, 1 otherwise.

#ifdef SN_PLUGIN

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <stdexcept>

using namespace boost::safe_numbers;

// Constant zero divisor (the page's own example, compile_time_checks.adoc:66).
extern "C" int sn_plugin_const_div()
{
    try
    {
        return static_cast<int>(static_cast<std::uint32_t>(u32 {10U} / u32 {0U}));
    }
    catch (const std::domain_error&)
    {
        return -1;
    }
}

// Runtime operands; the zero divisor is tested before the division (the shape of L05-F2-01).
extern "C" int sn_plugin_runtime_div(const int num, const int den)
{
    const i32 n {num};
    const i32 d {den};
    try
    {
        if (d == i32 {0})
        {
            // expected: the division throws std::domain_error
            return static_cast<int>(static_cast<std::int32_t>(n / d)) + 1000;
        }
        return static_cast<int>(static_cast<std::int32_t>(n / d));
    }
    catch (const std::domain_error&)
    {
        return -1;
    }
}

#else

#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <dlfcn.h>

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::printf("usage: host <shared library>\n");
        return 2;
    }

    void* const lib {dlopen(argv[1], RTLD_LAZY | RTLD_LOCAL)};
    if (lib == nullptr)
    {
        // RTLD_LAZY normally defers function binding; a loader that binds eagerly fails here
        std::printf("VIOLATION: the shared library built with the macro does not load: %s\n", dlerror());
        return 1;
    }

    using const_fn = int (*)();
    using runtime_fn = int (*)(int, int);
    const auto const_div {reinterpret_cast<const_fn>(dlsym(lib, "sn_plugin_const_div"))};
    const auto runtime_div {reinterpret_cast<runtime_fn>(dlsym(lib, "sn_plugin_runtime_div"))};
    if (const_div == nullptr || runtime_div == nullptr)
    {
        std::printf("setup problem: symbols not found\n");
        return 2;
    }

    int bad {0};

    // Control inside the same library: a division that does not fail.
    if (runtime_div(sn::opaque(10), sn::opaque(2)) != 5)
    {
        std::printf("setup problem: 10 / 2 != 5\n");
        return 2;
    }

    {
        const auto r {sn::run_in_child([&] { std::_Exit(const_div() == -1 ? 40 : 41); })};
        if (r.how != sn::child_end::exited || r.code != 40)
        {
            std::printf("VIOLATION: u32{10U} / u32{0U} inside a try block did not throw std::domain_error: the process ended with %s %s\n",
                        r.describe().c_str(), r.out.substr(0, r.out.find('\n')).c_str());
            ++bad;
        }
    }
    {
        const auto zero {sn::opaque(0)};
        const auto r {sn::run_in_child([&] { std::_Exit(runtime_div(10, zero) == -1 ? 40 : 41); })};
        if (r.how != sn::child_end::exited || r.code != 40)
        {
            std::printf("VIOLATION: i32 n / d with runtime d == 0 inside a try block did not throw std::domain_error: the process ended with %s %s\n",
                        r.describe().c_str(), r.out.substr(0, r.out.find('\n')).c_str());
            ++bad;
        }
    }

    if (bad == 0)
    {
        std::printf("ok: both operations threw std::domain_error and the library caught it\n");
    }
    return bad == 0 ? 0 : 1;
}

#endif
