// L04-F2-01: the exception text of unsigned division and modulo by zero in constant
// evaluation differs from the runtime what() of the same operation.
//
// Three build modes of this one TU (see run.sh):
//   -DSN_CONSTANT_SIDE=<case>  one failing constexpr initializer; the build must fail and its
//                              diagnostic is saved to <dir>/case_<case>.log
//   (no macro)                 runtime side: prints what() per case and compares it with the
//                              saved diagnostic. argv[1] is <dir>.
//   -DSN_CXX26_SIDE            GCC -std=c++26 only: catches the exception inside a constant
//                              expression and compares what() directly.

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;
using b128u = boost::int128::uint128;

// case id, type, operator, zero or erroring right operand
#define SN_CASES(X)                                         \
    X(0, u8, std::uint8_t, /, 0)                            \
    X(1, u8, std::uint8_t, %, 0)                            \
    X(2, u16, std::uint16_t, /, 0)                          \
    X(3, u16, std::uint16_t, %, 0)                          \
    X(4, u32, std::uint32_t, /, 0)                          \
    X(5, u32, std::uint32_t, %, 0)                          \
    X(6, u64, std::uint64_t, /, 0)                          \
    X(7, u64, std::uint64_t, %, 0)                          \
    X(8, u128, b128u, /, 0)                                 \
    X(9, u128, b128u, %, 0)                                 \
    X(10, sat_u8, std::uint8_t, /, 0)                       \
    X(11, sat_u32, std::uint32_t, %, 0)                     \
    /* controls: forms whose two texts agree */             \
    X(12, i8, std::int8_t, /, 0)                            \
    X(13, i64, std::int64_t, %, 0)                          \
    X(14, u8, std::uint8_t, -, 1)

constexpr int first_control {12};

#if defined(SN_CONSTANT_SIDE)

#define X(id, T, B, OP, RHS)                                                         \
    template <>                                                                      \
    struct pick<id>                                                                  \
    {                                                                                \
        static constexpr auto run() { return T {B {0}} OP T {static_cast<B>(RHS)}; } \
    };
template <int>
struct pick;
SN_CASES(X)
#undef X

// Not a constant expression: the operation errors
constexpr auto failing {pick<SN_CONSTANT_SIDE>::run()};

int main()
{
    return 0;
}

#elif defined(SN_CXX26_SIDE)

struct text
{
    std::array<char, 128> s {};
    bool threw {};
};

template <typename F>
constexpr auto capture(F f) -> text
{
    text t {};
    try
    {
        static_cast<void>(f());
    }
    catch (const std::exception& e)
    {
        t.threw = true;
        const char* w {e.what()};
        for (std::size_t i {}; w[i] != '\0' && i + 1 < t.s.size(); ++i)
        {
            t.s[i] = w[i];
        }
    }
    return t;
}

int main()
{
    int violations {};
    #define X(id, T, B, OP, RHS)                                                                  \
    {                                                                                             \
        constexpr auto ce {capture([] { return T {B {0}} OP T {static_cast<B>(RHS)}; })};          \
        const auto rt {capture([] { return T {sn::opaque(B {0})} OP T {sn::opaque(static_cast<B>(RHS))}; })}; \
        const bool same {ce.threw && rt.threw && std::strcmp(ce.s.data(), rt.s.data()) == 0};      \
        if (!ce.threw || !rt.threw)                                                               \
        {                                                                                         \
            std::printf("SETUP: case %d did not throw in both contexts\n", id);                   \
            return 2;                                                                             \
        }                                                                                         \
        if (id >= first_control && !same)                                                         \
        {                                                                                         \
            std::printf("SETUP: control case %d differs\n", id);                                  \
            return 2;                                                                             \
        }                                                                                         \
        if (!same)                                                                                \
        {                                                                                         \
            ++violations;                                                                         \
            std::printf("VIOLATION: %s{0} %s %s{%d}: what() in constant evaluation is \"%s\", at runtime \"%s\"\n", \
                        #T, #OP, #T, RHS, ce.s.data(), rt.s.data());                              \
        }                                                                                         \
    }
    SN_CASES(X)
    #undef X
    std::printf("C++26 constexpr exceptions: %d of %d forms differ\n", violations, first_control);
    return violations != 0 ? 1 : 0;
}

#else

template <typename F>
auto runtime_what(F f) -> std::string
{
    try
    {
        static_cast<void>(f());
    }
    catch (const std::exception& e)
    {
        return e.what();
    }
    return "<no exception>";
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::printf("usage: repro <dir with case_<n>.log>\n");
        return 2;
    }
    int violations {};
    #define X(id, T, B, OP, RHS)                                                                  \
    {                                                                                             \
        const auto rt {runtime_what([] { return T {sn::opaque(B {0})} OP T {sn::opaque(static_cast<B>(RHS))}; })}; \
        std::ifstream in {std::string {argv[1]} + "/case_" #id ".log"};                           \
        const std::string log {std::istreambuf_iterator<char> {in}, std::istreambuf_iterator<char> {}}; \
        /* with the compile-time assertions on, a signed control stops at the assertion */       \
        const bool asserted {log.find("_compile_assert_fail") != std::string::npos};              \
        if (!in || rt == "<no exception>" || (!asserted && log.find("constant expression") == std::string::npos)) \
        {                                                                                         \
            std::printf("SETUP: case %d: no constant-expression diagnostic or no runtime exception\n", id); \
            return 2;                                                                             \
        }                                                                                         \
        const bool same {log.find("\"" + rt + "\"") != std::string::npos};                        \
        if (id >= first_control && !same && !asserted)                                            \
        {                                                                                         \
            std::printf("SETUP: control case %d: runtime text \"%s\" not in the diagnostic\n", id, rt.c_str()); \
            return 2;                                                                             \
        }                                                                                         \
        if (!same && id < first_control)                                                          \
        {                                                                                         \
            ++violations;                                                                         \
            const auto pos {log.find("throw std::")};                                             \
            const auto end {pos == std::string::npos ? pos : log.find('\n', pos)};                \
            std::printf("VIOLATION: %s{0} %s %s{%d}: runtime what() is \"%s\"; the constant-evaluation diagnostic shows: %s\n", \
                        #T, #OP, #T, RHS, rt.c_str(),                                             \
                        pos == std::string::npos ? "<no throw line>" : log.substr(pos, end - pos).c_str()); \
        }                                                                                         \
    }
    SN_CASES(X)
    #undef X
    std::printf("%d of %d forms: the text thrown in constant evaluation differs from the runtime what()\n", violations, first_control);
    return violations != 0 ? 1 : 0;
}

#endif
