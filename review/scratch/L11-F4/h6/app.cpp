// Application-style code with no try block: SN_VALID valid uses of the operator on runtime values,
// then one constant violation. SN_WHERE 1: main; 2: static function called once from main;
// 3: external function.
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

#if SN_OP == 1
#define VALID(k) acc = acc + n / u32 {k##U};
#define BAD acc = acc + n / u32{0};
#elif SN_OP == 2
#define VALID(k) acc = (acc << u32 {1U}) >> u32 {1U};
#define BAD acc = acc + (n << u32{40});
#elif SN_OP == 3
#define VALID(k) acc = acc * u32 {k##U};
#define BAD acc = acc + u32{65536} * u32{65536};
#endif

#define BODY \
    u32 acc {1U}; \
    SN_VALID_LINES \
    BAD \
    return acc;

#if SN_VALID == 0
#define SN_VALID_LINES
#elif SN_VALID == 1
#define SN_VALID_LINES VALID(1)
#elif SN_VALID == 2
#define SN_VALID_LINES VALID(1) VALID(2)
#elif SN_VALID == 4
#define SN_VALID_LINES VALID(1) VALID(2) VALID(3) VALID(4)
#elif SN_VALID == 8
#define SN_VALID_LINES VALID(1) VALID(2) VALID(3) VALID(4) VALID(5) VALID(6) VALID(7) VALID(9)
#endif

#if SN_WHERE == 1
static u32 dummy(u32 v) { return v; }
int main(int argc, char**)
{
    const u32 n {static_cast<std::uint32_t>(argc)};
    const auto r {[&]() -> u32 { BODY }()};
    std::printf("%u\n", static_cast<std::uint32_t>(dummy(r)));
    return 0;
}
#elif SN_WHERE == 2
static u32 compute(const u32 n) { BODY }
int main(int argc, char**)
{
    std::printf("%u\n", static_cast<std::uint32_t>(compute(u32 {static_cast<std::uint32_t>(argc)})));
    return 0;
}
#elif SN_WHERE == 3
u32 compute(const u32 n) { BODY }
int main(int argc, char**)
{
    std::printf("%u\n", static_cast<std::uint32_t>(compute(u32 {static_cast<std::uint32_t>(argc)})));
    return 0;
}
#endif
