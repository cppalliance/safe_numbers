# C.POLICY.TYPE.1, C.POLICY.ALIAS.1, C.POLICY.WIDEN.1/.2, C.HANDLER.CONCEPT.1
EXTRA_INC = '''
struct stateful { int state; template <typename T> constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; } };
struct nonconst { template <typename T> constexpr auto on_error(const error_kind, const T value, const char*) noexcept -> T { return value; } };
struct ret_int { template <typename T> constexpr auto on_error(const error_kind, const T, const char*) const noexcept -> int { return 0; } };
struct ret_void { template <typename T> constexpr auto on_error(const error_kind, const T, const char*) const noexcept -> void { } };
struct two_args { template <typename T> constexpr auto on_error(const error_kind, const T value) const noexcept -> T { return value; } };
struct no_member { };
struct only8 { constexpr auto on_error(const error_kind, const std::uint8_t value, const char*) const noexcept -> std::uint8_t { return value; } };
struct only32 { constexpr auto on_error(const error_kind, const std::uint32_t value, const char*) const noexcept -> std::uint32_t { return value; } };
struct thrower { template <typename T> auto on_error(const error_kind, const T, const char*) const -> T { throw 1; } };
struct base_h { template <typename T> constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; } };
struct derived_h : base_h { };
struct static_h { template <typename T> static constexpr auto on_error(const error_kind, const T value, const char*) noexcept -> T { return value; } };
struct virt_h { virtual ~virt_h() = default; template <typename T> constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; } };
struct private_h { private: template <typename T> constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; } };
struct ref_h { template <typename T> auto on_error(const error_kind, const T& value, const char*) const noexcept -> const T& { return value; } };
'''
def fn(*lines):
    return 'void test()\n{\n%s\n}\n' % '\n'.join('    ' + l for l in lines)
def cases():
    out = []
    R = lambda n, *l: out.append((n, 'R', fn(*l)))
    A = lambda n, *l: out.append((n, 'A', fn(*l)))
    for pol in ('checked', 'overflow_tuple', 'widen'):
        R('TYPE u8 %s' % pol, 'detail::unsigned_integer_basis<std::uint8_t, overflow_policy::%s> x {};' % pol)
        R('TYPE i32 %s' % pol, 'detail::signed_integer_basis<std::int32_t, overflow_policy::%s> x {};' % pol)
        R('TYPE f32 %s' % pol, 'detail::float_basis<float, overflow_policy::%s> x {};' % pol)
        R('TYPE u128 %s' % pol, 'detail::unsigned_integer_basis<boost::int128::uint128, overflow_policy::%s> x {};' % pol)
    R('TYPE f32 strict', 'detail::float_basis<float, overflow_policy::strict> x {};')
    R('TYPE basic_f32<strict>', 'basic_f32<strict> x {};')
    R('TYPE basic_f64<strict>', 'basic_f64<strict> x {};')
    R('TYPE u8 NTTP 3', 'detail::unsigned_integer_basis<std::uint8_t, 3> x {};')
    R('TYPE u8 NTTP saturating{}', 'detail::unsigned_integer_basis<std::uint8_t, saturating{}> x {};')
    R('TYPE u8 NTTP true', 'detail::unsigned_integer_basis<std::uint8_t, true> x {};')
    R('TYPE u8 NTTP error_kind', 'detail::unsigned_integer_basis<std::uint8_t, error_kind::overflow> x {};')
    R('TYPE u8 NTTP 1.5', 'detail::unsigned_integer_basis<std::uint8_t, 1.5> x {};')
    R('TYPE u8 NTTP nullptr', 'detail::unsigned_integer_basis<std::uint8_t, nullptr> x {};')
    R('TYPE basic_u8<int>', 'basic_u8<int> x {};')
    R('TYPE basic_u8<bool>', 'basic_u8<bool> x {};')
    R('TYPE basic_u8<error_kind>', 'basic_u8<error_kind> x {};')
    R('TYPE basic_u8<u8>', 'basic_u8<u8> x {};')
    R('TYPE basic_i32<std::uint8_t>', 'basic_i32<std::uint8_t> x {};')
    R('TYPE basic_f32<float>', 'basic_f32<float> x {};')
    R('TYPE basic_u8<overflow_policy>', 'basic_u8<overflow_policy> x {};')
    for (h, why) in (('stateful', 'stateful'), ('nonconst', 'non-const on_error'), ('ret_int', 'returns int'), ('ret_void', 'returns void'), ('two_args', 'two parameters'),
                     ('no_member', 'no on_error'), ('virt_h', 'polymorphic'), ('private_h', 'private on_error'), ('ref_h', 'returns a reference')):
        R('HANDLER basic_u16<%s> (%s)' % (h, why), 'basic_u16<%s> x {};' % h)
        R('HANDLER basic_i32<%s> (%s)' % (h, why), 'basic_i32<%s> x {};' % h)
        R('HANDLER basic_f64<%s> (%s)' % (h, why), 'basic_f64<%s> x {};' % h)
    R('HANDLER basic_u16<only8>', 'basic_u16<only8> x {};')
    R('HANDLER basic_u8<only32>', 'basic_u8<only32> x {};')
    R('HANDLER basic_i32<only32>', 'basic_i32<only32> x {};')
    R('HANDLER basic_f32<only32>', 'basic_f32<only32> x {};')
    R('HANDLER lambda', 'basic_u8<decltype([](error_kind, std::uint8_t v, const char*) { return v; })> x {};')
    A('HANDLER basic_u8<only8>', 'basic_u8<only8> x {}; ++x;')
    A('HANDLER basic_u32<only32>', 'basic_u32<only32> x {}; --x;')
    A('HANDLER thrower', 'basic_u8<thrower> x {}; basic_i64<thrower> y {}; basic_f32<thrower> z {}; static_assert(!noexcept(x + x)); static_assert(!noexcept(z * z));')
    A('HANDLER derived', 'basic_u8<derived_h> x {}; basic_u8<base_h> y {}; static_assert(!std::is_same_v<decltype(x), decltype(y)>); (void)(x + x);')
    A('HANDLER static on_error', 'basic_u8<static_h> x {}; (void)(x - x);')
    A('HANDLER every width', 'basic_u8<wh> a {}; basic_u16<wh> b {}; basic_u32<wh> c {}; basic_u64<wh> d {}; basic_u128<wh> e {}; basic_i8<wh> f {}; basic_i16<wh> g {}; basic_i32<wh> h {}; basic_i64<wh> i {}; basic_i128<wh> j {}; basic_f32<wh> k {}; basic_f64<wh> l {}; (void)(e * e); (void)(j / j); (void)(l / l);')
    A('ALIAS identities', 'static_assert(std::is_same_v<basic_u8<>, u8>); static_assert(std::is_same_v<basic_u8<throwing>, u8>); static_assert(std::is_same_v<basic_u8<saturating>, sat_u8>); static_assert(std::is_same_v<basic_u8<strict>, strict_u8>);',
      'static_assert(std::is_same_v<basic_u128<saturating>, sat_u128>); static_assert(std::is_same_v<basic_i32<>, i32>); static_assert(std::is_same_v<basic_i32<saturating>, sat_i32>); static_assert(std::is_same_v<basic_i128<strict>, strict_i128>);',
      'static_assert(std::is_same_v<basic_f32<>, f32>); static_assert(std::is_same_v<basic_f64<saturating>, sat_f64>); static_assert(std::is_same_v<basic_f64<throwing>, f64>);',
      'static_assert(sat_u8::error_policy == overflow_policy::saturate); static_assert(u8::error_policy == overflow_policy::throw_exception); static_assert(strict_i32::error_policy == overflow_policy::strict); static_assert(sat_f32::error_policy == overflow_policy::saturate);',
      'static_assert(std::is_same_v<std::remove_cv_t<decltype(hu8::error_policy)>, wh>);')
    for t, init in (('u128', 'u128{boost::int128::uint128{1U}}'), ('i128', 'i128{boost::int128::int128{1}}'), ('sat_u128', 'sat_u128{boost::int128::uint128{1U}}'),
                    ('strict_i128', 'strict_i128{boost::int128::int128{1}}'), ('basic_u128<wh>', 'basic_u128<wh>{boost::int128::uint128{1U}}')):
        for f in ('widening_add', 'widening_mul', 'add<overflow_policy::widen>', 'mul<overflow_policy::widen>'):
            R('WIDEN %s(%s)' % (f, t), 'auto v {%s};' % init, '(void)%s(v, v);' % f)
    for t, init in (('u8', 'u8{std::uint8_t{1}}'), ('i32', 'i32{1}'), ('u64', 'u64{std::uint64_t{1}}'), ('sat_u8', 'sat_u8{std::uint8_t{1}}')):
        for f in ('sub<overflow_policy::widen>', 'div<overflow_policy::widen>', 'mod<overflow_policy::widen>'):
            R('WIDEN %s(%s)' % (f, t), 'auto v {%s};' % init, '(void)%s(v, v);' % f)
        A('WIDEN widening_add/mul %s' % t, 'auto v {%s};' % init, '(void)widening_add(v, v); (void)widening_mul(v, v); (void)add<overflow_policy::widen>(v, v); (void)mul<overflow_policy::widen>(v, v);')
    A('WIDEN result types', 'static_assert(std::is_same_v<decltype(widening_add(u8{}, u8{})), u16>); static_assert(std::is_same_v<decltype(widening_mul(u64{}, u64{})), u128>); static_assert(std::is_same_v<decltype(widening_mul(i32{}, i32{})), i64>);',
      'static_assert(std::is_same_v<decltype(widening_add(sat_u8{}, sat_u8{})), sat_u16>); static_assert(std::is_same_v<decltype(widening_add(i64{}, i64{})), i128>); static_assert(noexcept(widening_add(u8{}, u8{})));')
    return out
