// L05-F2-03 validator: which code shapes are affected. Same two-role layout as min.cpp.
//   A  constant operands (documented as diagnosed)
//   B  runtime operands, zero divisor tested on the same path (hunter's second case)
//   C  runtime operands, plain a / b (documented as never diagnosed); control

#ifdef SN_PLUGIN

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <stdexcept>

using namespace boost::safe_numbers;

extern "C" int shape_a()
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

extern "C" int shape_b(const int num, const int den)
{
    const i32 n {num};
    const i32 d {den};
    try
    {
        if (d == i32 {0})
        {
            return static_cast<int>(static_cast<std::int32_t>(n / d)) + 1000;
        }
        return static_cast<int>(static_cast<std::int32_t>(n / d));
    }
    catch (const std::domain_error&)
    {
        return -1;
    }
}

extern "C" int shape_c(const int num, const int den)
{
    try
    {
        return static_cast<int>(static_cast<std::int32_t>(i32 {num} / i32 {den}));
    }
    catch (const std::domain_error&)
    {
        return -1;
    }
}

#else

#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <sys/wait.h>
#include <unistd.h>

volatile int zero {0};

template <class F>
int in_child(const char* name, F f)
{
    std::fflush(nullptr);
    const pid_t pid {fork()};
    if (pid == 0)
    {
        _exit(f() == -1 ? 40 : 41);
    }
    int status {0};
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) == 40)
    {
        std::printf("  %s: returned -1 (exception thrown and caught)\n", name);
        return 0;
    }
    if (WIFSIGNALED(status))
    {
        std::printf("  %s: VIOLATION: killed by signal %d\n", name, WTERMSIG(status));
    }
    else
    {
        std::printf("  %s: VIOLATION: exit status %d\n", name, WEXITSTATUS(status));
    }
    return 1;
}

int main(int argc, char** argv)
{
    void* const lib {dlopen(argv[1], RTLD_LAZY | RTLD_LOCAL)};
    if (lib == nullptr)
    {
        std::printf("  dlopen failed: %s\n", dlerror());
        return 1;
    }
    const auto a {reinterpret_cast<int (*)()>(dlsym(lib, "shape_a"))};
    const auto b {reinterpret_cast<int (*)(int, int)>(dlsym(lib, "shape_b"))};
    const auto c {reinterpret_cast<int (*)(int, int)>(dlsym(lib, "shape_c"))};
    if (a == nullptr || b == nullptr || c == nullptr)
    {
        return 2;
    }
    if (b(10, 2) != 5 || c(10, 2) != 5)
    {
        std::printf("  setup problem: 10 / 2 != 5\n");
        return 2;
    }
    int bad {0};
    bad += in_child("A const 10/0      ", [&] { return a(); });
    bad += in_child("B guarded n/d, d=0", [&] { return b(10, zero); });
    bad += in_child("C plain n/d, d=0  ", [&] { return c(10, zero); });
    return bad == 0 ? 0 : 1;
}

#endif
