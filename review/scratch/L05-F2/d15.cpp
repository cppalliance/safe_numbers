#include <boost/safe_numbers.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
using namespace boost::safe_numbers;
struct my_error {};
struct h_throw
{
    template <typename T>
    [[noreturn]] auto on_error(error_kind, T, const char*) const -> T { throw my_error {}; }
};
template <typename F> void run(const char* what, F f)
{
    const auto r {sn::run_in_child(f)};
    std::printf("%-55s -> %s\n", what, r.describe().c_str());
}
int main()
{
    run("abs_diff(i8{127}, i8{-128})", [] { (void)abs_diff(i8 {sn::opaque(std::int8_t {127})}, i8 {sn::opaque(std::int8_t {-128})}); });
    run("abs_diff(sat_i8{127}, sat_i8{-128})", [] { const auto v {abs_diff(sat_i8 {sn::opaque(std::int8_t {127})}, sat_i8 {sn::opaque(std::int8_t {-128})})}; std::printf("%d", static_cast<int>(static_cast<std::int8_t>(v))); });
    run("abs_diff(basic_i8<h_throw>{127}, {-128})", [] { (void)abs_diff(basic_i8<h_throw> {sn::opaque(std::int8_t {127})}, basic_i8<h_throw> {sn::opaque(std::int8_t {-128})}); });
    run("div_ceil(u32{10}, u32{0})", [] { (void)div_ceil(u32 {sn::opaque(10U)}, u32 {sn::opaque(0U)}); });
    run("div_ceil(sat_u32{10}, sat_u32{0})", [] { (void)div_ceil(sat_u32 {sn::opaque(10U)}, sat_u32 {sn::opaque(0U)}); });
    run("next_multiple_of(u8{255}, u8{2})", [] { (void)next_multiple_of(u8 {sn::opaque(std::uint8_t {255})}, u8 {sn::opaque(std::uint8_t {2})}); });
    run("div_ceil(basic_u32<h_throw>{10}, {0})", [] { (void)div_ceil(basic_u32<h_throw> {sn::opaque(10U)}, basic_u32<h_throw> {sn::opaque(0U)}); });
    return 0;
}
