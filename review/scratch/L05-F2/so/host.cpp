#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
int main(int argc, char** argv)
{
    void* h {dlopen(argv[1], argc > 2 ? RTLD_NOW : RTLD_LAZY)};
    if (h == nullptr)
    {
        std::printf("dlopen failed: %s\n", dlerror());
        return 3;
    }
    using f0 = int (*)();
    using f2 = int (*)(int, int);
    const auto ratio {reinterpret_cast<f2>(dlsym(h, "plugin_ratio"))};
    const auto cst {reinterpret_cast<f0>(dlsym(h, "plugin_const"))};
    std::printf("plugin_ratio(10, 2) = %d\n", ratio(10, 2));
    std::fflush(stdout);
    std::printf("plugin_ratio(10, 0) = %d\n", ratio(10, std::atoi("0")));
    std::fflush(stdout);
    std::printf("plugin_const() = %d\n", cst());
    return 0;
}
