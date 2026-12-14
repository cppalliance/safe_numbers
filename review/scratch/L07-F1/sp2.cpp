// Shape bisect: which combination of uses makes gcc -O2 read an unordered <=> as equivalent?
#include <boost/safe_numbers/floats.hpp>
#include "oracle/opaque.hpp"
#include <compare>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

#define SHAPE(NAME, BODY) \
template <class T> [[gnu::noinline]] int NAME(const T a, const T b) { int r {0}; BODY return r; }

SHAPE(s_all,
    r |= (a == b) ? 1 : 0;
    r |= (a < b) ? 4 : 0;
    const auto o {a <=> b};
    r |= (o == std::partial_ordering::less) ? 64 : 0;
    r |= (o == std::partial_ordering::greater) ? 128 : 0;
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;)

SHAPE(s_four,
    const auto o {a <=> b};
    r |= (o == std::partial_ordering::less) ? 64 : 0;
    r |= (o == std::partial_ordering::greater) ? 128 : 0;
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;)

SHAPE(s_eq_un,
    const auto o {a <=> b};
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;)

SHAPE(s_eqop_then,
    r |= (a == b) ? 1 : 0;
    const auto o {a <=> b};
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;)

SHAPE(s_ltop_then,
    r |= (a < b) ? 4 : 0;
    const auto o {a <=> b};
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;)

SHAPE(s_ltop_iseq,
    r |= (a < b) ? 4 : 0;
    r |= std::is_eq(a <=> b) ? 256 : 0;)

SHAPE(s_neop_iseq,
    r |= (a != b) ? 2 : 0;
    r |= std::is_eq(a <=> b) ? 256 : 0;)

SHAPE(s_gtop_iseq,
    r |= (a > b) ? 16 : 0;
    r |= std::is_eq(a <=> b) ? 256 : 0;)

SHAPE(s_ltgt_un,
    r |= (a < b) ? 4 : 0;
    r |= (a > b) ? 16 : 0;
    r |= ((a <=> b) == std::partial_ordering::unordered) ? 512 : 0;)

template <class T> [[gnu::noinline]] std::partial_ordering cmp3(const T a, const T b, bool& lt) { lt = a < b; return a <=> b; }

template <class T>
void show(const char* ty, const typename T::basis_type x, const typename T::basis_type y)
{
    const T a {sn::opaque(x)};
    const T b {sn::opaque(y)};
    bool lt {};
    const auto o {cmp3(a, b, lt)};
    std::printf("%-6s %g ? %g: all=0x%x four=0x%x eq_un=0x%x eqop_then=0x%x ltop_then=0x%x ltop_iseq=0x%x neop_iseq=0x%x gtop_iseq=0x%x ltgt_un=0x%x cmp3=%s\n",
                ty, static_cast<double>(x), static_cast<double>(y), s_all(a, b), s_four(a, b), s_eq_un(a, b), s_eqop_then(a, b),
                s_ltop_then(a, b), s_ltop_iseq(a, b), s_neop_iseq(a, b), s_gtop_iseq(a, b), s_ltgt_un(a, b),
                o == std::partial_ordering::unordered ? "unordered" : o == std::partial_ordering::equivalent ? "equivalent" : "other");
}

// same shapes on the bare types
struct bare32 { using basis_type = float; float v; explicit bare32(float x) : v {x} {} };

int main()
{
    const float nan {std::numeric_limits<float>::quiet_NaN()};
    show<f32>("f32", 1.0f, nan);
    show<f32>("f32", nan, 1.0f);
    show<f32>("f32", nan, nan);
    show<f64>("f64", 1.0, std::numeric_limits<double>::quiet_NaN());
    show<sat_f32>("sat32", 1.0f, nan);
    const float xo {sn::opaque(1.0f)};
    const float yo {sn::opaque(nan)};
    bool lt {};
    const auto o {cmp3(xo, yo, lt)};
    std::printf("float  1 ? nan: all=0x%x four=0x%x eq_un=0x%x eqop_then=0x%x ltop_then=0x%x ltop_iseq=0x%x neop_iseq=0x%x gtop_iseq=0x%x ltgt_un=0x%x cmp3=%s\n",
                s_all(xo, yo), s_four(xo, yo), s_eq_un(xo, yo), s_eqop_then(xo, yo), s_ltop_then(xo, yo), s_ltop_iseq(xo, yo),
                s_neop_iseq(xo, yo), s_gtop_iseq(xo, yo), s_ltgt_un(xo, yo),
                o == std::partial_ordering::unordered ? "unordered" : o == std::partial_ordering::equivalent ? "equivalent" : "other");
    const double xd {sn::opaque(1.0)};
    const double yd {sn::opaque(std::numeric_limits<double>::quiet_NaN())};
    std::printf("double 1 ? nan: all=0x%x four=0x%x eq_un=0x%x eqop_then=0x%x ltop_then=0x%x ltop_iseq=0x%x neop_iseq=0x%x gtop_iseq=0x%x ltgt_un=0x%x\n",
                s_all(xd, yd), s_four(xd, yd), s_eq_un(xd, yd), s_eqop_then(xd, yd), s_ltop_then(xd, yd), s_ltop_iseq(xd, yd),
                s_neop_iseq(xd, yd), s_gtop_iseq(xd, yd), s_ltgt_un(xd, yd));
    return 0;
}
