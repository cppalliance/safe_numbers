#!/bin/sh
# H11: compile probes around bounded types (leads for an F4 hunter; nothing here is an F1 oracle)
# usage: h11_api_probe.sh <config>
cfg=${1:-gcc-O2}
tmp=/tmp/sn-L06F1-api
pre='#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <functional>
#include <cstdio>
using namespace boost::safe_numbers;
using B = bounded_uint<0U, 100U>;
using W = bounded_uint<0U, 1000U>;
using S = bounded_int<-100, 100>;
'
probe()
{
    name=$1; body=$2
    printf '%s\nint main() { %s }\n' "$pre" "$body" > $tmp/p.cpp
    if review/harness/bin/sn-cxx $cfg $tmp/p.cpp -o $tmp/p > $tmp/p.log 2>&1; then
        out=$($tmp/p 2>&1); echo "compiles   $name  => $out"
    else
        echo "rejected   $name  ($(grep -m1 'error' $tmp/p.log | sed 's/^.*error: //' | cut -c1-90))"
    fi
}
probe "ctor from bool"                 'B x (true); std::printf("%d", (int)static_cast<std::uint8_t>(x)); return 0;'
probe "brace ctor from bool"           'B x {true}; std::printf("%d", (int)static_cast<std::uint8_t>(x)); return 0;'
probe "if (bounded_uint u8 basis)"     'B x {std::uint8_t{5}}; std::printf("%d", x ? 1 : 0); return 0;'
probe "if (bounded_uint u16 basis)"    'W x {std::uint16_t{5}}; try { std::printf("%d", x ? 1 : 0); } catch (const std::exception& e) { std::printf("throws %s", e.what()); } return 0;'
probe "if (bounded_int)"               'S x {std::int8_t{5}}; std::printf("%d", x ? 1 : 0); return 0;'
probe "unary minus on bounded_uint"    'B x {std::uint8_t{5}}; auto y {-x}; return 0;'
probe "unary plus on bounded_uint"     'B x {std::uint8_t{5}}; auto y {+x}; return 0;'
probe "operator %="                    'B x {std::uint8_t{5}}; x %= x; return 0;'
probe "mixed bounds +"                 'B x {std::uint8_t{5}}; W y {std::uint16_t{5}}; auto z {x + y}; return 0;'
probe "equal-valued bounds, other type" 'B x {std::uint8_t{5}}; bounded_uint<0ULL, 100ULL> y {std::uint8_t{5}}; std::printf("%d", x == y); return 0;'
probe "bounded + basis"                'B x {std::uint8_t{5}}; auto z {x + u8{1}}; return 0;'
probe "bounded + builtin"              'B x {std::uint8_t{5}}; auto z {x + 1}; return 0;'
probe "bounded == builtin"             'B x {std::uint8_t{5}}; std::printf("%d", x == 5); return 0;'
probe "implicit from builtin"          'B x = std::uint8_t{5}; return 0;'
probe "implicit to builtin"            'B x {std::uint8_t{5}}; std::uint8_t y = x; return 0;'
probe "ctor from wider safe type"      'B x {u32{300U}}; return 0;'
probe "static_cast from wider safe"    'auto x {static_cast<B>(u32{300U})}; return 0;'
probe "ref wrapper +"                  'B x {std::uint8_t{5}}; B y {std::uint8_t{7}}; auto z {std::ref(x) + std::ref(y)}; std::printf("%d", (int)static_cast<std::uint8_t>(z)); return 0;'
probe "bitand"                         'B x {std::uint8_t{5}}; auto z {x & x}; return 0;'
probe "shift"                          'B x {std::uint8_t{5}}; auto z {x << x}; return 0;'
probe "bounded_uint signed bounds"     'bounded_uint<0, 100> x {std::uint8_t{5}}; return 0;'
probe "bounded_int unsigned bounds"    'bounded_int<0U, 100U> x {std::int8_t{5}}; return 0;'
probe "bounded_uint char bounds"       'bounded_uint<(char)97, (char)122> x {std::uint8_t{100}}; std::printf("%d", (int)static_cast<std::uint8_t>(std::numeric_limits<decltype(x)>::max())); return 0;'
probe "bounded_uint Max == Min"        'bounded_uint<5U, 5U> x {std::uint8_t{5}}; return 0;'
probe "bounded_int float bounds"       'bounded_int<-0.5, 0.5> x {std::int8_t{0}}; std::printf("min %d max %d", (int)static_cast<std::int8_t>(std::numeric_limits<decltype(x)>::min()), (int)static_cast<std::int8_t>(std::numeric_limits<decltype(x)>::max())); return 0;'
probe "bounded_float int ctor arg"     'bounded_float<0.0, 1.0> x (1); std::printf("%g", static_cast<double>(x)); return 0;'
probe "bounded_float unary minus"      'bounded_float<-1.0, 1.0> x {0.5}; auto y {-x}; return 0;'
probe "bounded_float to f64 cast"      'bounded_float<-1.0, 1.0> x {0.5}; auto y {static_cast<f64>(x)}; return 0;'
probe "bounded_float mixed bounds"     'bounded_float<-1.0, 1.0> x {0.5}; bounded_float<0.0, 1.0> y {0.5}; auto z {x + y}; return 0;'
probe "bounded_float +0/-0 bound types" 'bounded_float<0.0, 1.0> x {0.5}; bounded_float<-0.0, 1.0> y {0.5}; std::printf("%d", x == y); return 0;'
probe "bounded_float float+double mix" 'bounded_float<0.0f, 1.0f> x {0.5f}; bounded_float<0.0, 1.0> y {0.5}; std::printf("%d", x == y); return 0;'
