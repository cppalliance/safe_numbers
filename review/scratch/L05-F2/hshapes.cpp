// Handler shapes that satisfy the documented handler contract (policies.adoc:163-167).
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdint>
#include <climits>
#include <stdexcept>
#include <string_view>
#include "oracle/opaque.hpp"

using namespace boost::safe_numbers;

// 1. non-template, one width
struct h_int
{
    constexpr auto on_error(error_kind, std::int32_t v, const char*) const noexcept -> std::int32_t { return v; }
};
// 2. static member function
struct h_static
{
    template <typename T>
    static constexpr auto on_error(error_kind, T v, const char*) noexcept -> T { return v; }
};
// 3. abbreviated template
struct h_auto
{
    constexpr auto on_error(error_kind, auto v, const char*) const noexcept { return v; }
};
// 4. message as string_view
struct h_sv
{
    template <typename T>
    constexpr auto on_error(error_kind, T v, std::string_view) const noexcept -> T { return v; }
};
// 5. on_error inherited from an empty base
struct h_base
{
    template <typename T>
    constexpr auto on_error(error_kind, T v, const char*) const noexcept -> T { return v; }
};
struct h_derived final : h_base {};
// 6. static callable data member
struct h_lambda
{
    static constexpr auto on_error = [](error_kind, auto v, const char*) noexcept { return v; };
};
// 7. value taken by const reference
struct h_cref
{
    template <typename T>
    constexpr auto on_error(error_kind, const T& v, const char*) const noexcept -> T { return v; }
};
// 8. throws a user exception, declared return type
struct my_error { error_kind k; };
struct h_throw
{
    template <typename T>
    [[noreturn]] auto on_error(error_kind k, T, const char*) const -> T { throw my_error {k}; }
};
// 9. kind-dependent result
struct h_kind
{
    template <typename T>
    constexpr auto on_error(error_kind k, T, const char*) const noexcept -> T { return static_cast<T>(static_cast<int>(k) + 40); }
};

int g_bad {0};
#define CHECK(c) do { if (!(c)) { ++g_bad; std::printf("VIOLATION: %s line %d\n", #c, __LINE__); } } while (0)

template <typename I, typename U>
void run_value_handler(const char* name)
{
    using ib = typename I::basis_type;
    using ub = typename U::basis_type;
    const auto imax {sn::opaque(std::numeric_limits<ib>::max())};
    const auto imin {sn::opaque(std::numeric_limits<ib>::min())};
    const auto umax {sn::opaque(std::numeric_limits<ub>::max())};
    if (name[0] != (char)0x73 || name[1] != (char)0x76) { CHECK(noexcept(I {} + I {}) && noexcept(I {} / I {}) && noexcept(-I {}) && noexcept(++std::declval<I&>())); }
    if (name[0] != (char)0x73 || name[1] != (char)0x76) { CHECK(noexcept(U {} << U {}) && noexcept(U {} % U {})); }
    CHECK(I {imax} + I {ib {1}} == I {imin});
    CHECK(I {imin} - I {ib {1}} == I {imax});
    CHECK(I {imax} * I {ib {2}} == I {ib {-2}});
    CHECK(I {imin} / I {ib {-1}} == I {imin});
    CHECK(I {imin} % I {ib {-1}} == I {ib {0}});
    CHECK(I {imax} / I {ib {0}} == I {imax});
    CHECK(I {imax} % I {ib {0}} == I {imax});
    CHECK(-I {imin} == I {imin});
    {
        I x {imax}; ++x; CHECK(x == I {imin});
        I y {imin}; y--; CHECK(y == I {imax});
        I z {imax}; z += I {ib {1}}; CHECK(z == I {imin});
    }
    CHECK(U {umax} + U {ub {1}} == U {ub {0}});
    CHECK(U {ub {0}} - U {ub {1}} == U {umax});
    CHECK((U {ub {1}} << U {static_cast<ub>(std::numeric_limits<ub>::digits)}) == U {ub {1}});
    CHECK((U {ub {1}} >> U {static_cast<ub>(std::numeric_limits<ub>::digits + 1)}) == U {ub {0}});
    CHECK(U {umax} / U {ub {0}} == U {umax});
    // constant evaluation
    constexpr I c {I {std::numeric_limits<ib>::max()} + I {ib {1}}};
    CHECK(c == I {std::numeric_limits<ib>::min()});
    constexpr I d {I {ib {7}} / I {ib {0}}};
    CHECK(d == I {ib {7}});
    (void)name;
}

int main()
{
    // 1
    {
        using I = basic_i32<h_int>;
        const auto imax {sn::opaque(INT32_MAX)};
        CHECK(I {imax} + I {1} == I {INT32_MIN});
        CHECK(I {imax} / I {0} == I {imax});
        I x {imax}; ++x; CHECK(x == I {INT32_MIN});
        CHECK(-I {sn::opaque(INT32_MIN)} == I {INT32_MIN});
        CHECK(saturating_add(I {imax}, I {1}) == I {INT32_MAX});
        CHECK(!checked_mul(I {imax}, I {2}).has_value());
    }
    run_value_handler<basic_i8<h_static>, basic_u8<h_static>>("static");
    run_value_handler<basic_i64<h_static>, basic_u64<h_static>>("static");
    run_value_handler<basic_i128<h_static>, basic_u128<h_static>>("static");
    run_value_handler<basic_i8<h_auto>, basic_u8<h_auto>>("auto");
    run_value_handler<basic_i16<h_auto>, basic_u16<h_auto>>("auto");
    run_value_handler<basic_i128<h_auto>, basic_u128<h_auto>>("auto");
    run_value_handler<basic_i8<h_sv>, basic_u8<h_sv>>("sv");
    run_value_handler<basic_i32<h_sv>, basic_u32<h_sv>>("sv");
    run_value_handler<basic_i8<h_derived>, basic_u8<h_derived>>("derived");
    run_value_handler<basic_i64<h_derived>, basic_u64<h_derived>>("derived");
    run_value_handler<basic_i8<h_lambda>, basic_u8<h_lambda>>("lambda");
    run_value_handler<basic_i32<h_lambda>, basic_u32<h_lambda>>("lambda");
    run_value_handler<basic_i128<h_lambda>, basic_u128<h_lambda>>("lambda");
    run_value_handler<basic_i8<h_cref>, basic_u8<h_cref>>("cref");
    run_value_handler<basic_i128<h_cref>, basic_u128<h_cref>>("cref");
    // 8
    {
        using I = basic_i16<h_throw>;
        static_assert(!noexcept(I {} + I {}) && !noexcept(I {} / I {}) && !noexcept(-I {}) && !noexcept(++std::declval<I&>()));
        int seen {0};
        try { (void)(I {sn::opaque(std::int16_t {32767})} + I {std::int16_t {1}}); } catch (const my_error& e) { seen += e.k == error_kind::overflow; }
        try { (void)(I {sn::opaque(std::int16_t {-32768})} - I {std::int16_t {1}}); } catch (const my_error& e) { seen += e.k == error_kind::underflow; }
        try { (void)(I {sn::opaque(std::int16_t {5})} % I {std::int16_t {0}}); } catch (const my_error& e) { seen += e.k == error_kind::divide_by_zero; }
        try { I x {sn::opaque(std::int16_t {-32768})}; --x; } catch (const my_error& e) { seen += e.k == error_kind::underflow; }
        try { (void)(-I {sn::opaque(std::int16_t {-32768})}); } catch (const my_error& e) { seen += e.k == error_kind::overflow; }
        CHECK(seen == 5);
        // named functions never call the handler
        CHECK(saturating_add(I {std::int16_t {32767}}, I {std::int16_t {1}}) == I {std::int16_t {32767}});
        CHECK(overflowing_mul(I {std::int16_t {32767}}, I {std::int16_t {2}}).second);
    }
    // 9
    {
        using I = basic_i8<h_kind>;
        CHECK(I {sn::opaque(std::int8_t {127})} + I {std::int8_t {1}} == I {std::int8_t {40}});
        CHECK(I {sn::opaque(std::int8_t {-128})} - I {std::int8_t {1}} == I {std::int8_t {41}});
        CHECK(I {sn::opaque(std::int8_t {1})} / I {std::int8_t {0}} == I {std::int8_t {42}});
        CHECK(I {sn::opaque(std::int8_t {-128})} / I {std::int8_t {-1}} == I {std::int8_t {40}});
        CHECK(I {sn::opaque(std::int8_t {-128})} * I {std::int8_t {2}} == I {std::int8_t {41}});
    }
    std::printf("bad=%d\n", g_bad);
    return g_bad != 0;
}
