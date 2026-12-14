// L05-F2-03 validator minimization. No harness oracle headers.
//
// One source, two roles:
//   -DSN_PLUGIN   shared library with one function: u32{10} / u32{0} inside try/catch.
//   (default)     host: dlopen(argv[1]), call the function in a forked child.
//
// Expected with the library built WITHOUT BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT:
//   the division throws std::domain_error, the plugin catches it and returns -1.
// C.CA.NOCHANGE.1: a library that builds WITH the macro must behave the same.
// Host exit: 0 same behavior, 1 behavior differs, 2 setup problem.

#ifdef SN_PLUGIN

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <stdexcept>

extern "C" int plugin_div_by_zero()
{
    using boost::safe_numbers::u32;
    try
    {
        return static_cast<int>(static_cast<std::uint32_t>(u32 {10U} / u32 {0U}));
    }
    catch (const std::domain_error&)
    {
        return -1;
    }
}

#else

#include <cstdio>
#include <dlfcn.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        return 2;
    }
    const int mode {argc > 2 ? RTLD_NOW : RTLD_LAZY};
    void* const lib {dlopen(argv[1], mode | RTLD_LOCAL)};
    if (lib == nullptr)
    {
        std::printf("VIOLATION: dlopen failed: %s\n", dlerror());
        return 1;
    }
    const auto fn {reinterpret_cast<int (*)()>(dlsym(lib, "plugin_div_by_zero"))};
    if (fn == nullptr)
    {
        return 2;
    }

    std::fflush(nullptr);
    const pid_t pid {fork()};
    if (pid < 0)
    {
        return 2;
    }
    if (pid == 0)
    {
        _exit(fn() == -1 ? 40 : 41);
    }
    int status {0};
    if (waitpid(pid, &status, 0) != pid)
    {
        return 2;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 40)
    {
        std::printf("ok: std::domain_error thrown and caught, plugin returned -1\n");
        return 0;
    }
    if (WIFSIGNALED(status))
    {
        std::printf("VIOLATION: child killed by signal %d instead of returning -1\n", WTERMSIG(status));
    }
    else
    {
        std::printf("VIOLATION: child exit status %d instead of 40\n", WEXITSTATUS(status));
    }
    return 1;
}

#endif
