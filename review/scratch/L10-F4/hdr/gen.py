uses = {
 'iostream': ('unsigned_integers', '#include <sstream>', 'std::ostringstream os; os << u32 {5U}; std::istringstream is {"7"}; u32 v {}; is >> v;'),
 'iostream_f': ('floats', '#include <sstream>', 'std::ostringstream os; os << f64 {5.0}; std::istringstream is {"7"}; f64 v {}; is >> v;'),
 'iostream_b': ('bounded_integers', '#include <sstream>', 'std::ostringstream os; os << bounded_uint<1U, 9U> {std::uint8_t {5}}; bounded_int<-5, 5> v {std::int8_t {1}}; std::istringstream is {"2"}; is >> v;'),
 'charconv': ('signed_integers', '', 'char buf[64] {}; (void)boost::charconv::to_chars(buf, buf + 64, i32 {5}); i32 v {}; (void)boost::charconv::from_chars(buf, buf + 1, v);'),
 'charconv_f': ('floats', '', 'char buf[64] {}; (void)boost::charconv::to_chars(buf, buf + 64, f32 {5.0F}); f32 v {}; (void)boost::charconv::from_chars(buf, buf + 1, v);'),
 'charconv_b': ('bounded_floats', '', 'char buf[64] {}; (void)boost::charconv::to_chars(buf, buf + 64, bounded_float<0.0, 9.0> {5.0}); bounded_float<0.0, 9.0> v {1.0}; (void)boost::charconv::from_chars(buf, buf + 1, v);'),
 'format': ('signed_integers', '#include <string>', '(void)std::format("{}", i64 {5});'),
 'format_f': ('floats', '#include <string>', '(void)std::format("{}", f64 {5.0});'),
 'format_b': ('bounded_integers', '#include <string>', '(void)std::format("{}", bounded_int<-5, 5> {std::int8_t {1}});'),
 'format_bf': ('bounded_floats', '#include <string>', '(void)std::format("{}", bounded_float<0.0F, 9.0F> {1.0F});'),
 'functional': ('floats', '#include <unordered_set>', 'std::unordered_set<f32> s; s.insert(f32 {1.0F});'),
 'functional_b': ('bounded_floats', '#include <unordered_set>', 'std::unordered_set<bounded_float<0.0, 1.0>> s; s.insert(bounded_float<0.0, 1.0> {1.0});'),
 'functional_i': ('signed_integers', '#include <unordered_set>', 'std::unordered_set<i128> s; s.insert(i128 {boost::int128::int128 {1}});'),
 'numeric': ('signed_integers', '', '(void)gcd(i32 {4}, i32 {6}); (void)lcm(i64 {4}, i64 {6}); (void)midpoint(i128 {boost::int128::int128 {1}}, i128 {boost::int128::int128 {5}});'),
 'numeric_u': ('unsigned_integers', '', '(void)gcd(u32 {4U}, u32 {6U}); (void)midpoint(u128 {boost::int128::uint128 {1U}}, u128 {boost::int128::uint128 {5U}});'),
 'integer_utilities': ('signed_integers', '', '(void)abs_diff(i32 {4}, i32 {6});'),
 'integer_utilities_b': ('bounded_integers', '', '(void)abs_diff(bounded_uint<0U, 9U> {std::uint8_t {4}}, bounded_uint<0U, 9U> {std::uint8_t {6}});'),
 'bit': ('bounded_integers', '', '(void)popcount(bounded_uint<0U, 9U> {std::uint8_t {4}});'),
 'byte_conversions': ('signed_integers', '', '(void)to_be_bytes(i32 {4}); (void)to_le(i64 {4});'),
 'cmath': ('floats', '', '(void)sqrt(f64 {4.0}); (void)lround(f32 {1.5F});'),
 'limits': ('floats', '', '(void)std::numeric_limits<f32>::max(); (void)std::numeric_limits<bounded_float<0.0, 1.0>>::max();'),
 'literals': ('floats', '', 'using namespace boost::safe_numbers::literals; (void)(1.5_f32 + 2.5_f32); (void)(1_u128 + 2_u128);'),
}
for name, (typ, inc, body) in uses.items():
    h = name.split('_')[0] if name.split('_')[0] not in ('integer', 'byte') else '_'.join(name.split('_')[:2])
    for order in (0, 1):
        a = '#include <boost/safe_numbers/%s.hpp>' % h
        b = '#include <boost/safe_numbers/%s.hpp>' % typ
        src = '\n'.join([a, b] if order == 0 else [b, a]) + '\n' + inc + '\n#include <cstdint>\nusing namespace boost::safe_numbers;\nint main()\n{\n    ' + body + '\n    return 0;\n}\n'
        open('use_%s_%d.cpp' % (name, order), 'w').write(src)
