// Constant-evaluability probe (PLAN 2.6, 6.2 item 5).
//
//   SN_IS_CONSTANT(expr)   true iff expr is a constant expression (a bool constant expression itself)
//
// expr is wrapped in a captureless lambda used as a template argument, so it may only name
// literals, constexpr variables, types and template parameters, never runtime locals.
// The primary form is a concept over std::integral_constant<int, ((void)F(), 0)>.
// SN_IS_CONSTANT_SFINAE is the same test through a defaulted template argument.
// Both were proven on GCC 16, Apple Clang 21 and Clang 23, in C++20 and C++26 (selftest).
//
//   static_assert(SN_IS_CONSTANT(u8 {1} + u8 {1}));
//   static_assert(!SN_IS_CONSTANT(u8 {255} + u8 {1}));   // throws: not a constant expression

#ifndef SN_HARNESS_CONSTEXPR_PROBE_HPP
#define SN_HARNESS_CONSTEXPR_PROBE_HPP

#include <type_traits>

namespace sn
{

template <auto F>
concept constant_evaluable = requires { typename std::integral_constant<int, ((void)F(), 0)>; };

template <auto F, int = ((void)F(), 0)>
constexpr bool constant_evaluable_sfinae(int)
{
    return true;
}

template <auto F>
constexpr bool constant_evaluable_sfinae(long)
{
    return false;
}

} // namespace sn

#define SN_IS_CONSTANT(...) (::sn::constant_evaluable<[] { return (__VA_ARGS__); }>)
#define SN_IS_CONSTANT_SFINAE(...) (::sn::constant_evaluable_sfinae<[] { return (__VA_ARGS__); }>(0))

#endif // SN_HARNESS_CONSTEXPR_PROBE_HPP
