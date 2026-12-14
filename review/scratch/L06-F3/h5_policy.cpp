// H5: do the policy free functions accept bounded operands?
#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
using bu = bounded_uint<10U, 100U>;
using bi = bounded_int<-100, 100>;
template <class T>
constexpr bool any_policy_fn {
    requires(T a) { saturating_add(a, a); } || requires(T a) { checked_add(a, a); } || requires(T a) { overflowing_add(a, a); } ||
    requires(T a) { strict_add(a, a); } || requires(T a) { widening_add(a, a); } || requires(T a) { add<overflow_policy::saturate>(a, a); } ||
    requires(T a) { saturating_sub(a, a); } || requires(T a) { saturating_mul(a, a); } || requires(T a) { checked_div(a, a); } ||
    requires(T a) { overflowing_mul(a, a); } || requires(T a) { checked_mod(a, a); }};
int main()
{
    std::printf("bounded_uint accepted by a policy function: %d\n", static_cast<int>(any_policy_fn<bu>));
    std::printf("bounded_int accepted by a policy function: %d\n", static_cast<int>(any_policy_fn<bi>));
    std::printf("u8 accepted (control): %d\n", static_cast<int>(any_policy_fn<u8>));
    return 0;
}
