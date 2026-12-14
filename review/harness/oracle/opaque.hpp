// opaque(v): returns v, but the optimizer can no longer see its value.
// Use it to feed inputs that must not be constant-folded: under gcc-ca a constant erroring
// operand is a build error by contract (C.CA.DIAG.1), and constexpr-vs-runtime tests need
// a genuinely runtime operand. Works for any trivially copyable type (u128 included).

#ifndef SN_HARNESS_OPAQUE_HPP
#define SN_HARNESS_OPAQUE_HPP

namespace sn
{

template <class T>
[[gnu::noinline]] T opaque(T v)
{
    asm volatile("" : : "r"(&v) : "memory");
    return v;
}

} // namespace sn

#endif // SN_HARNESS_OPAQUE_HPP
