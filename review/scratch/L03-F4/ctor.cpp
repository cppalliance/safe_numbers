// Scouting: construction forms (C.API.BOOL.1, C.API.FLOATCTOR.1, C.API.IMPLICIT.1, C.UINT.CTOR.1).
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <vector>
#include <functional>
#include <optional>
#include <atomic>
#include <bitset>
#include <type_traits>
using namespace boost::safe_numbers;

struct recorder
{
    template <typename T>
    constexpr auto on_error(error_kind, T fallback, const char*) const noexcept -> T { return fallback; }
};

int main()
{
    bool flag {true};
    int r {0};
    // ---- must be rejected: bool arguments ----
#if CASE == 1 // R u8(bool)
    const u8 x(flag);
#elif CASE == 2 // R u8{true}
    const u8 x {true};
#elif CASE == 3 // R static_cast<u16>(bool)
    const auto x {static_cast<u16>(flag)};
#elif CASE == 4 // R (u32)bool C-style
    const auto x {(u32)flag};
#elif CASE == 5 // R u64(bool)
    const u64 x(flag);
#elif CASE == 6 // R u128(bool)
    const u128 x(flag);
#elif CASE == 7 // R u128{true}
    const u128 x {true};
#elif CASE == 8 // R i8(bool)
    const i8 x(flag);
#elif CASE == 9 // R i128{false}
    const i128 x {false};
#elif CASE == 10 // R sat_u8(bool)
    const sat_u8 x(flag);
#elif CASE == 11 // R strict_i32{true}
    const strict_i32 x {true};
#elif CASE == 12 // R basic_u16<recorder>(bool)
    const basic_u16<recorder> x(flag);
#elif CASE == 13 // R u8(const bool&) through a reference
    const bool& ref {flag};
    const u8 x(ref);
#elif CASE == 14 // R u8(a < b) comparison result
    const u8 a {}; const u8 b {};
    const u8 x(a < b);
#elif CASE == 15 // R std::vector<u8>::emplace_back(bool)
    std::vector<u8> v; v.emplace_back(flag);
#elif CASE == 16 // R std::optional<u8>{std::in_place, true}
    const std::optional<u8> o {std::in_place, true};
#elif CASE == 17 // R f32(bool)
    const f32 x(flag);
#elif CASE == 18 // R f64{true}
    const f64 x {true};
    // ---- arguments that are bool in everything but the type (observations) ----
#elif CASE == 20 // ? u8(std::vector<bool>::reference)
    std::vector<bool> vb {true};
    const u8 x(vb[0]);
    r = static_cast<int>(static_cast<std::uint8_t>(x));
#elif CASE == 21 // ? u8(std::true_type{})
    const u8 x(std::true_type {});
#elif CASE == 22 // ? u8(std::atomic<bool>)
    std::atomic<bool> ab {true};
    const u8 x(ab);
#elif CASE == 23 // ? u8(std::bitset<8>::reference)
    std::bitset<8> bs {1};
    const u8 x(bs[0]);
#elif CASE == 24 // ? u8(bool bit-field)
    struct { bool b : 1; } s {true};
    const u8 x(s.b);
#elif CASE == 25 // ? u8(std::reference_wrapper<bool>)
    const u8 x(std::ref(flag));
#elif CASE == 26 // ? u8(+flag) promoted bool
    const u8 x(+flag);
#elif CASE == 27 // ? u128(std::vector<bool>::reference)
    std::vector<bool> vb {true};
    const u128 x(vb[0]);
    // ---- must be rejected: float construction from a non-basis type ----
#elif CASE == 30 // R f32{1.5}
    const f32 x {1.5};
#elif CASE == 31 // R f64{1.5f}
    const f64 x {1.5f};
#elif CASE == 32 // R f32{1}
    const f32 x {1};
#elif CASE == 33 // R f32(1.5L)
    const f32 x(1.5L);
#elif CASE == 34 // R f64(f32)
    const f64 x(f32 {1.5f});
#elif CASE == 35 // R f32(f64)
    const f32 x(f64 {1.5});
#elif CASE == 36 // R sat_f32(f32)
    const sat_f32 x(f32 {1.5f});
#elif CASE == 37 // R f32(u8)
    const f32 x(u8 {});
#elif CASE == 38 // R static_cast<f64>(1.5f)
    const auto x {static_cast<f64>(1.5f)};
#elif CASE == 39 // R f32(std::reference_wrapper<double>)
    double d {1.5};
    const f32 x(std::ref(d));
#elif CASE == 40 // R f64(i32)
    const f64 x(i32 {1});
#elif CASE == 41 // R f32 x = 1.5f (implicit)
    const f32 x = 1.5f;
#elif CASE == 42 // R f32 x = {1.5f} (copy-list)
    const f32 x = {1.5f};
    // ---- must compile ----
#elif CASE == 50 // C f32{1.5f}, f64{1.5}, const float lvalue, float&
    float fv {1.5f}; const float cf {2.5f}; float& fr {fv};
    const f32 a {1.5f}; const f64 b {1.5}; const f32 c {cf}; const f32 d {fr}; const f32 e(fv);
    r = (a == e && c > d && b > f64 {1.0}) ? 0 : 1;
#elif CASE == 51 // C f32 copy from non-const lvalue and rvalue
    f32 a {1.5f}; const f32 b {a}; const f32 c {f32 {2.5f}}; f32 d {}; d = a;
    r = (b == a && c > d) ? 0 : 1;
#elif CASE == 52 // C f32(std::reference_wrapper<float>) ?
    float fv {1.5f};
    const f32 x(std::ref(fv));
#elif CASE == 53 // C u8{255}, u32{42U}, u64{0}, i8{-128}, default
    const u8 a {255}; const u32 b {42U}; const u64 c {0}; const i8 d {-128}; const u16 e {}; u16 f; f = e;
    r = (a > u8 {} && b > u32 {} && c == u64 {} && d < i8 {} && f == e) ? 0 : 1;
#elif CASE == 54 // C sat_u8{static_cast<std::uint8_t>(u8)} documented route
    const u8 b {7};
    const sat_u8 s {static_cast<std::uint8_t>(b)};
    r = s == sat_u8 {7} ? 0 : 1;
#elif CASE == 55 // C f64{static_cast<double>(static_cast<float>(f32))} documented route
    const f32 a {1.5f};
    const f64 b {static_cast<double>(static_cast<float>(a))};
    r = b == f64 {1.5} ? 0 : 1;
    // ---- must be rejected: implicit forms ----
#elif CASE == 60 // R u8 x = 1
    const u8 x = 1;
#elif CASE == 61 // R u8 x = {1}
    const u8 x = {1};
#elif CASE == 62 // R std::uint8_t y = u8
    const std::uint8_t y = u8 {1};
#elif CASE == 63 // R function argument int -> u32
    const auto f {[](u32 v) { return v; }};
    static_cast<void>(f(1U));
#elif CASE == 64 // R return 1 from a function returning u8
    const auto f {[]() -> u8 { return 1; }};
    static_cast<void>(f());
#elif CASE == 65 // R return {1} from a function returning u8
    const auto f {[]() -> u8 { return {1}; }};
    static_cast<void>(f());
#elif CASE == 66 // R aggregate member init S{1}
    struct S { u8 a; };
    const S s {1};
#elif CASE == 67 // R assignment x = 5
    u8 x {}; x = 5;
#elif CASE == 68 // R assignment x = {5}
    u8 x {}; x = {5};
#elif CASE == 69 // R switch (u32)
    switch (u32 {1U}) { default: break; }
#elif CASE == 70 // R array index arr[u32]
    int arr[2] {}; r = arr[u32 {1U}];
#elif CASE == 71 // R u8{256} narrowing constant
    const u8 x {256};
#elif CASE == 72 // R u8{-1}
    const u8 x {-1};
#elif CASE == 73 // R u32{1.0}
    const u32 x {1.0};
#elif CASE == 74 // R i8{128}
    const i8 x {128};
#elif CASE == 75 // R std::uint32_t y = f(u32) ternary mixing: flag ? u32 : 1U
    const auto y {flag ? u32 {1U} : 1U};
#elif CASE == 76 // R u32 from nullptr
    const u32 x(nullptr);
#elif CASE == 77 // R u64 from pointer
    const u64 x(&flag);
#elif CASE == 78 // R new int[u32]
    auto* p {new int[u32 {2U}]}; delete[] p;
#elif CASE == 79 // R f32 x = f32{} + 1.0f
    const auto x {f32 {} + 1.0f};
#elif CASE == 80 // R u8 == 0 literal zero
    r = (u8 {} == 0) ? 0 : 1;
#elif CASE == 81 // R enum class scoped -> u8
    enum class E : std::uint8_t { a = 1 };
    const u8 x(E::a);
#elif CASE == 82 // R std::byte -> u8
    const u8 x(std::byte {1});
#endif
    return r;
}
