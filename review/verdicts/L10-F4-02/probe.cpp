// Validator probe: which compound-assignment forms accept a wrapper operand. One build per PROBE.
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <cstdint>
#include <functional>

using namespace boost::safe_numbers;

int main()
{
    u32 a {std::uint32_t {10}};
    u32 b {std::uint32_t {3}};
    bounded_uint<0U, 100U> x {std::uint8_t {10}};
    bounded_uint<0U, 100U> y {std::uint8_t {3}};
    bounded_int<-50, 50> p {std::int8_t {10}};
    bounded_int<-50, 50> q {std::int8_t {3}};
    i32 s {std::int32_t {10}};
    i32 t {std::int32_t {3}};
    (void)a; (void)b; (void)x; (void)y; (void)p; (void)q; (void)s; (void)t;

#if PROBE == 1
    // Wrapper on the left of a bitwise compound assignment
    std::ref(a) &= b;
    return 0;
#elif PROBE == 2
    // Wrapper on the left of a bounded compound assignment
    std::ref(x) += y;
    return 0;
#elif PROBE == 3
    // Wrapper on the right of a bounded_int compound assignment: 10 + 3
    p += std::ref(q);
    return p == bounded_int<-50, 50> {std::int8_t {13}} ? 0 : 1;
#elif PROBE == 4
    // Wrapper on the right of a signed arithmetic compound assignment: 10 + 3
    s += std::ref(t);
    return static_cast<std::int32_t>(s) == 13 ? 0 : 1;
#elif PROBE == 5
    // Explicit unwrap, the user's workaround: 10 + 3
    a += std::ref(b).get();
    return static_cast<std::uint32_t>(a) == 13U ? 0 : 1;
#elif PROBE == 6
    // Wrapper on the left of a binary operator, for comparison: 10 + 3
    return static_cast<std::uint32_t>(std::ref(a) + b) == 13U ? 0 : 1;
#elif PROBE == 7
    // Mixed width through the compound template: must stay rejected, and how
    u8 n {std::uint8_t {1}};
    a += n;
    return 0;
#endif
}
