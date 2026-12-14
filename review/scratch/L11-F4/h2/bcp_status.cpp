// Standalone probe (no library): __builtin_constant_p of a status computed the way
// signed_intrin_add / signed_intrin_sub compute it, with constant operands, after inlining.
#include <climits>
#include <cstdio>

enum class status { no_error, overflow, underflow };

template <class T>
constexpr status classify(const T lhs) noexcept { return lhs >= 0 ? status::overflow : status::underflow; }

template <class T>
status intrin_add(const T lhs, const T rhs, T& result)
{
    if (__builtin_add_overflow(lhs, rhs, &result)) { return classify(lhs); }
    return status::no_error;
}

template <class T>
status intrin_mul(const T lhs, const T rhs, T& result)
{
    if (__builtin_mul_overflow(lhs, rhs, &result)) { return (lhs < 0) != (rhs < 0) ? status::underflow : status::overflow; }
    return status::no_error;
}

template <class T>
bool unsigned_intrin_sub(const T lhs, const T rhs, T& result) { return __builtin_sub_overflow(lhs, rhs, &result); }

// the shapes of the guards
template <class T>
[[gnu::noinline]] int signed_add_condition(const T a, const T b)
{
    T r {};
    const auto s {intrin_add(a, b, r)};
    return __builtin_constant_p(s == status::no_error);
}
template <class T>
[[gnu::noinline]] int signed_mul_condition(const T a, const T b)
{
    T r {};
    const auto s {intrin_mul(a, b, r)};
    return __builtin_constant_p(s == status::no_error);
}
template <class T>
[[gnu::noinline]] int unsigned_sub_condition(const T a, const T b)
{
    T r {};
    const bool underflowed {unsigned_intrin_sub(a, b, r)};
    return __builtin_constant_p(!underflowed);
}
template <class T>
[[gnu::noinline]] int operands(const T a, const T b) { return __builtin_constant_p(a) && __builtin_constant_p(b); }

// callers with constants; the callees are cloned or inlined by -O2 as in the library's chain
[[gnu::always_inline]] inline int f1() { return signed_add_condition<int>(INT_MAX, 1); }

template <class T>
[[gnu::always_inline]] inline int add_inl(const T a, const T b)
{
    T r {};
    const auto s {intrin_add(a, b, r)};
    return __builtin_constant_p(s == status::no_error);
}
template <class T>
[[gnu::always_inline]] inline int mul_inl(const T a, const T b)
{
    T r {};
    const auto s {intrin_mul(a, b, r)};
    return __builtin_constant_p(s == status::no_error);
}
template <class T>
[[gnu::always_inline]] inline int usub_inl(const T a, const T b)
{
    T r {};
    const bool underflowed {unsigned_intrin_sub(a, b, r)};
    return __builtin_constant_p(!underflowed);
}
template <class T>
[[gnu::always_inline]] inline int operands_inl(const T a, const T b) { return __builtin_constant_p(a) && __builtin_constant_p(b); }

int main()
{
    std::printf("signed add (status == no_error): overflowing %d, valid %d; signed mul: %d; unsigned sub (!underflowed): %d; operands named: %d\n",
                add_inl<int>(INT_MAX, 1), add_inl<int>(1, 2), mul_inl<int>(INT_MAX, 2), usub_inl<unsigned>(0U, 1U), operands_inl<int>(INT_MAX, 1));
    return 0;
}
