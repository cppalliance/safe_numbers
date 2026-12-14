# "Works with all safe number types" claims: every case must compile (A).
EXTRA_INC = '''
#include <boost/safe_numbers/random.hpp>
#include <iostream>
#include <sstream>
#include <format>
#include <random>
#include <string>
using b128 = bounded_uint<boost::int128::uint128{0U}, boost::int128::uint128{1U, 0U}>;
using bi128 = bounded_int<boost::int128::int128{-1, 0U}, boost::int128::int128{1, 0U}>;
using hi8 = basic_i8<wh>;
'''
T = {
 'u8': 'u8{std::uint8_t{1}}', 'u16': 'u16{std::uint16_t{1}}', 'u32': 'u32{1U}', 'u64': 'u64{std::uint64_t{1}}', 'u128': 'u128{boost::int128::uint128{1U}}',
 'i8': 'i8{std::int8_t{1}}', 'i16': 'i16{std::int16_t{1}}', 'i32': 'i32{1}', 'i64': 'i64{std::int64_t{1}}', 'i128': 'i128{boost::int128::int128{1}}',
 'f32': 'f32{1.0F}', 'f64': 'f64{1.0}',
 'sat_u8': 'sat_u8{std::uint8_t{1}}', 'strict_u8': 'strict_u8{std::uint8_t{1}}', 'hu8': 'hu8{std::uint8_t{1}}', 'sat_u128': 'sat_u128{boost::int128::uint128{1U}}',
 'sat_i32': 'sat_i32{1}', 'strict_i32': 'strict_i32{1}', 'hi32': 'hi32{1}', 'hi8': 'hi8{std::int8_t{1}}', 'sat_i128': 'sat_i128{boost::int128::int128{1}}',
 'sat_f32': 'sat_f32{1.0F}', 'sat_f64': 'sat_f64{1.0}', 'hf32': 'hf32{1.0F}',
 'bu10': 'bu10{std::uint8_t{1}}', 'bi5': 'bi5{std::int8_t{1}}', 'bf1': 'bf1{1.0F}', 'bd1': 'bd1{1.0}',
 'b128': 'b128{boost::int128::uint128{1U}}', 'bi128': 'bi128{boost::int128::int128{1}}',
}
UNS = ['u8','u16','u32','u64','u128','sat_u8','strict_u8','hu8','sat_u128','bu10','b128']
SGN = ['i8','i16','i32','i64','i128','sat_i32','strict_i32','hi32','hi8','sat_i128','bi5','bi128']
FLT = ['f32','f64','sat_f32','sat_f64','hf32','bf1','bd1']
NB_UNS = ['u8','u16','u32','u64','u128','sat_u8','strict_u8','hu8','sat_u128']
NB_SGN = ['i8','i16','i32','i64','i128','sat_i32','strict_i32','hi32','hi8','sat_i128']
NB_FLT = ['f32','f64','sat_f32','sat_f64','hf32']
def fn(t, *lines):
    return 'void test()\n{\n    auto v {%s};\n    using T = decltype(v);\n%s\n}\n' % (T[t], '\n'.join('    ' + l for l in lines))
def cases():
    out = []
    for t in UNS + SGN + FLT:
        out.append(('FEAT ostream << %s' % t, 'A', fn(t, 'std::ostringstream os; os << v;')))
        out.append(('FEAT istream >> %s' % t, 'A', fn(t, 'std::istringstream is {"1"}; is >> v;')))
        out.append(('FEAT wostream << %s' % t, 'A', fn(t, 'std::wostringstream os; os << v;')))
        out.append(('FEAT wistream >> %s' % t, 'A', fn(t, 'std::wistringstream is {L"1"}; is >> v;')))
        out.append(('FEAT std::format {} %s' % t, 'A', fn(t, '(void)std::format("{}", v);')))
        out.append(('FEAT std::format {:>8} %s' % t, 'A', fn(t, '(void)std::format("{:>8}", v);')))
        out.append(('FEAT std::hash %s' % t, 'A', fn(t, '(void)std::hash<T>{}(v); std::unordered_set<T> s; s.insert(v);')))
        out.append(('FEAT numeric_limits %s' % t, 'A', fn(t, 'static_assert(std::numeric_limits<T>::is_specialized); (void)std::numeric_limits<T>::max(); (void)std::numeric_limits<T>::lowest();')))
    for t in UNS + SGN:
        out.append(('FEAT to_chars %s' % t, 'A', fn(t, 'char buf[200] {}; (void)boost::charconv::to_chars(buf, buf + sizeof(buf), v); (void)boost::charconv::to_chars(buf, buf + sizeof(buf), v, 16);')))
        out.append(('FEAT from_chars %s' % t, 'A', fn(t, 'const char buf[] {"1"}; (void)boost::charconv::from_chars(buf, buf + 1, v); (void)boost::charconv::from_chars(buf, buf + 1, v, 16);')))
        out.append(('FEAT std::format {:x} %s' % t, 'A', fn(t, '(void)std::format("{:x}", v);')))
        out.append(('FEAT random %s' % t, 'A', fn(t, 'std::mt19937 rng {1}; boost::random::uniform_int_distribution<T> d; (void)d(rng);')))
        out.append(('FEAT abs_diff %s' % t, 'A', fn(t, '(void)abs_diff(v, v);')))
        out.append(('FEAT div_ceil %s' % t, 'A', fn(t, '(void)div_ceil(v, v);')))
        out.append(('FEAT next_multiple_of %s' % t, 'A', fn(t, '(void)next_multiple_of(v, v);')))
    for t in FLT:
        out.append(('FEAT to_chars %s' % t, 'A', fn(t, 'char buf[200] {}; (void)boost::charconv::to_chars(buf, buf + sizeof(buf), v); (void)boost::charconv::to_chars(buf, buf + sizeof(buf), v, boost::charconv::chars_format::scientific);')))
        out.append(('FEAT from_chars %s' % t, 'A', fn(t, 'const char buf[] {"1"}; (void)boost::charconv::from_chars(buf, buf + 1, v);')))
        out.append(('FEAT std::format {:.3f} %s' % t, 'A', fn(t, '(void)std::format("{:.3f}", v);')))
    for t in UNS:
        for f in ('has_single_bit', 'bit_ceil', 'bit_floor', 'bit_width', 'countl_zero', 'countl_one', 'countr_zero', 'countr_one', 'popcount'):
            out.append(('FEAT %s %s' % (f, t), 'A', fn(t, '(void)%s(v);' % f)))
    for t in NB_UNS:
        for f in ('isqrt', 'remove_trailing_zeros', 'is_power_10', 'is_power_2', 'ilog2', 'ilog10', 'byteswap', 'bitswap', 'to_be', 'from_be', 'to_le', 'from_le', 'to_be_bytes', 'to_le_bytes', 'to_ne_bytes'):
            out.append(('FEAT %s %s' % (f, t), 'A', fn(t, '(void)%s(v);' % f)))
        for f in ('ipow', 'ilog', 'gcd', 'lcm', 'midpoint'):
            out.append(('FEAT %s %s' % (f, t), 'A', fn(t, '(void)%s(v, v);' % f)))
        for f in ('rotl', 'rotr'):
            out.append(('FEAT %s %s' % (f, t), 'A', fn(t, '(void)%s(v, 1);' % f)))
        for f in ('saturating_add', 'overflowing_sub', 'checked_mul', 'strict_div', 'saturating_mod', 'saturating_shl', 'checked_shr', 'overflowing_shl', 'strict_shr',
                  'add<overflow_policy::throw_exception>', 'sub<overflow_policy::saturate>', 'mul<overflow_policy::checked>', 'div<overflow_policy::overflow_tuple>', 'mod<overflow_policy::strict>',
                  'shl<overflow_policy::saturate>', 'shr<overflow_policy::checked>'):
            out.append(('FEAT %s %s' % (f, t), 'A', fn(t, '(void)%s(v, v);' % f)))
    for t in NB_SGN:
        for f in ('gcd', 'lcm', 'midpoint',
                  'saturating_add', 'overflowing_sub', 'checked_mul', 'strict_div', 'saturating_mod',
                  'add<overflow_policy::throw_exception>', 'sub<overflow_policy::saturate>', 'mul<overflow_policy::checked>', 'div<overflow_policy::overflow_tuple>', 'mod<overflow_policy::strict>'):
            out.append(('FEAT %s %s' % (f, t), 'A', fn(t, '(void)%s(v, v);' % f)))
        for f in ('byteswap', 'bitswap', 'to_be', 'from_be', 'to_le', 'from_le', 'to_be_bytes', 'to_le_bytes', 'to_ne_bytes'):
            out.append(('FEAT %s %s' % (f, t), 'A', fn(t, '(void)%s(v);' % f)))
    for t in NB_FLT:
        for f in ('sqrt', 'abs', 'fabs', 'isnan', 'isfinite', 'floor', 'lround', 'ilogb', 'signbit', 'fpclassify'):
            out.append(('FEAT %s %s' % (f, t), 'A', fn(t, '(void)%s(v);' % f)))
        for f in ('pow', 'fmod', 'copysign', 'fmin', 'isless', 'overflowing_add', 'overflowing_div'):
            out.append(('FEAT %s %s' % (f, t), 'A', fn(t, '(void)%s(v, v);' % f)))
    for t in ('u8', 'u16', 'u32', 'u64', 'i8', 'i16', 'i32', 'i64', 'sat_u8', 'hu8', 'sat_i32', 'hi32'):
        out.append(('FEAT widening_add %s' % t, 'A', fn(t, '(void)widening_add(v, v); (void)widening_mul(v, v); (void)add<overflow_policy::widen>(v, v);')))
    return out
