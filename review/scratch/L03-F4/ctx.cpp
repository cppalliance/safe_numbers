// Scouting: integral constant contexts and library containers (C.API.IMPLICIT.1), alias existence.
#include <boost/safe_numbers.hpp>
#include <array>
#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>
using namespace boost::safe_numbers;

int main()
{
    int r {0};
#if CASE == 1 // R int arr[u8{3}]
    int arr[u8 {3}] {};
#elif CASE == 2 // R std::array<int, u32{3}>
    std::array<int, u32 {3U}> a {};
#elif CASE == 3 // R case u8{1}:
    switch (1) { case u8 {1}: break; default: break; }
#elif CASE == 4 // R enum { e = u8{1} }
    enum { e = u8 {1} };
#elif CASE == 5 // R bit-field width
    struct s { int b : u8 {3}; };
#elif CASE == 6 // R alignas(u8{8})
    alignas(u8 {8}) int x {};
#elif CASE == 7 // R std::vector<int> v(u64{5})
    std::vector<int> v(u64 {5U});
#elif CASE == 8 // R v[u64{1}]
    std::vector<int> v(3); r = v[u64 {1U}];
#elif CASE == 9 // R std::string(u64{3}, 'a')
    const std::string s(u64 {3U}, 'a');
#elif CASE == 10 // R pointer arithmetic p + u32
    int arr[4] {}; int* p {arr}; p = p + u32 {1U};
#elif CASE == 11 // R shift builtin by safe: 1 << u8{3}
    r = 1 << u8 {3};
#elif CASE == 12 // R if constexpr (i32{1})
    if constexpr (i32 {1}) { r = 1; }
#elif CASE == 13 // ? if constexpr (u8{1})
    if constexpr (u8 {1}) { r = 1; }
#elif CASE == 14 // R std::vector<u8> v {1, 2, 3}
    std::vector<u8> v {1, 2, 3};
#elif CASE == 15 // R std::array<u8, 2> a {1, 2}
    std::array<u8, 2> a {1, 2};
#elif CASE == 16 // C all aliases of api_reference.adoc exist
    static_assert(std::is_same_v<basic_u8<throwing>, u8> && std::is_same_v<basic_u16<saturating>, sat_u16> && std::is_same_v<basic_u32<strict>, strict_u32>);
    static_assert(std::is_same_v<basic_u64<>, u64> && std::is_same_v<basic_u128<saturating>, sat_u128> && std::is_same_v<basic_u128<strict>, strict_u128>);
    static_assert(std::is_same_v<basic_i8<throwing>, i8> && std::is_same_v<basic_i16<saturating>, sat_i16> && std::is_same_v<basic_i32<strict>, strict_i32>);
    static_assert(std::is_same_v<basic_i64<>, i64> && std::is_same_v<basic_i128<saturating>, sat_i128> && std::is_same_v<basic_i128<strict>, strict_i128>);
    static_assert(std::is_same_v<basic_f32<throwing>, f32> && std::is_same_v<basic_f64<saturating>, sat_f64> && std::is_same_v<basic_f32<saturating>, sat_f32>);
    const sat_u8 a {}; const sat_u64 b {}; const strict_u8 c {}; const strict_u16 d {}; const strict_u64 e {}; const sat_i8 f {}; const sat_i32 g {}; const sat_i64 h {};
    const strict_i8 i {}; const strict_i16 j {}; const strict_i64 k {}; const sat_u32 l {}; const strict_u128 m {}; const strict_i128 n {};
#elif CASE == 17 // C u8::basis_type etc. and static_cast<T::basis_type>
    static_assert(std::is_same_v<u8::basis_type, std::uint8_t> && std::is_same_v<i64::basis_type, std::int64_t> && std::is_same_v<f32::basis_type, float>);
    static_assert(std::is_same_v<u128::basis_type, boost::int128::uint128> && std::is_same_v<sat_i128::basis_type, boost::int128::int128>);
    static_assert(std::is_same_v<bounded_uint<0U, 255U>::basis_type, u8> && std::is_same_v<bounded_uint<0U, 256U>::basis_type, u16>);
    static_assert(std::is_same_v<bounded_int<-128, 127>::basis_type, i8> && std::is_same_v<bounded_int<-129, 127>::basis_type, i16>);
    static_assert(std::is_same_v<bounded_float<0.0f, 1.0f>::basis_type, f32> && std::is_same_v<bounded_float<0.0, 1.0>::basis_type, f64>);
    const u32 x {7U};
    r = static_cast<u32::basis_type>(x) == 7U ? 0 : 1;
#endif
    return r;
}
