// Whole-TU compile checks of the generic widen forms (H16).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
using namespace boost::safe_numbers;
using P = overflow_policy;
int main()
{
#if SN_CASE == 0
    const auto r {sub<P::widen>(u8 {1}, u8 {2})};
#elif SN_CASE == 1
    const auto r {div<P::widen>(u8 {1}, u8 {0})};
#elif SN_CASE == 2
    const auto r {mod<P::widen>(u8 {1}, u8 {0})};
#elif SN_CASE == 3
    const auto r {sub<P::widen>(i8 {-128}, i8 {1})};
#elif SN_CASE == 4
    const auto r {div<P::widen>(i8 {-128}, i8 {-1})};
#elif SN_CASE == 5
    const auto r {mod<P::widen>(i8 {1}, i8 {0})};
#elif SN_CASE == 6
    const auto r {add<P::widen>(u128 {boost::int128::uint128 {1U}}, u128 {boost::int128::uint128 {1U}})};
#elif SN_CASE == 7
    const auto r {mul<P::widen>(i128 {boost::int128::int128 {1}}, i128 {boost::int128::int128 {1}})};
#elif SN_CASE == 8
    const auto r {shr<P::widen>(u8 {1}, u8 {1})};
#elif SN_CASE == 9
    const auto r {shl<P::widen>(u128 {boost::int128::uint128 {1U}}, u128 {boost::int128::uint128 {1U}})};
#elif SN_CASE == 10
    const simd::vec<u8, 4> v {u8 {1}};
    const auto r {simd::shl<P::widen>(v, v)};
#elif SN_CASE == 11
    const simd::vec<u8, 4> v {u8 {1}};
    const auto r {simd::shr<P::widen>(v, v)};
#elif SN_CASE == 12
    const simd::vec<u8, 4> v {u8 {1}};
    const auto r {simd::sub<P::widen>(v, v)};
#endif
    static_cast<void>(r);
    return 0;
}
