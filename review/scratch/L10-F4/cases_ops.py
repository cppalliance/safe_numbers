# Disabled operations (C.API.FLOATOPS.1, C.API.SIGNEDBIT.1, C.API.UNARYMINUS.1, C.SINT.NOSHIFT.1),
# mixed named functions, wrapper forms, and the inverse (must compile) forms.
T = {
 'u8': 'u8{std::uint8_t{1}}', 'u16': 'u16{std::uint16_t{1}}', 'u32': 'u32{1U}', 'u64': 'u64{std::uint64_t{1}}', 'u128': 'u128{boost::int128::uint128{1U}}',
 'i8': 'i8{std::int8_t{1}}', 'i16': 'i16{std::int16_t{1}}', 'i32': 'i32{1}', 'i64': 'i64{std::int64_t{1}}', 'i128': 'i128{boost::int128::int128{1}}',
 'f32': 'f32{1.0F}', 'f64': 'f64{1.0}',
 'sat_u8': 'sat_u8{std::uint8_t{1}}', 'strict_u8': 'strict_u8{std::uint8_t{1}}', 'hu8': 'hu8{std::uint8_t{1}}', 'h2u8': 'h2u8{std::uint8_t{1}}',
 'sat_i32': 'sat_i32{1}', 'strict_i32': 'strict_i32{1}', 'hi32': 'hi32{1}', 'sat_u32': 'sat_u32{1U}',
 'sat_f32': 'sat_f32{1.0F}', 'sat_f64': 'sat_f64{1.0}', 'hf32': 'hf32{1.0F}',
 'bu10': 'bu10{std::uint8_t{1}}', 'bu20': 'bu20{std::uint8_t{1}}',
 'bi5': 'bi5{std::int8_t{1}}', 'bi6': 'bi6{std::int8_t{1}}',
 'bf1': 'bf1{1.0F}', 'bf2': 'bf2{1.0F}', 'bd1': 'bd1{1.0}',
 'int': '1', 'uint8_t': 'std::uint8_t{1}', 'float': '1.0F', 'double': '1.0',
}
def fn(body):
    return 'void test()\n{\n%s\n}\n' % '\n'.join('    ' + l for l in body)
def two(x, y, expr):
    return fn(['auto l {%s};' % T[x], 'auto r {%s};' % T[y], expr])
def one(x, expr):
    return fn(['auto a {%s};' % T[x], expr])

def cases():
    out = []
    # ---- C.API.FLOATOPS.1
    for t in ('f32', 'f64', 'sat_f32', 'sat_f64', 'hf32'):
        for op in ('+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>='):
            out.append(('FLOATOPS %s %s' % (t, op), 'R', two(t, t, 'l %s r;' % op)))
        for e in ('++a;', 'a++;', '--a;', 'a--;', '(void)(+a);', '(void)(-a);', '(void)(~a);', '(void)(!a);'):
            out.append(('FLOATOPS %s %s' % (t, e), 'R', one(t, e)))
        for op in ('%', '&', '|', '^', '<<', '>>'):
            out.append(('FLOATOPS %s %s' % (t, op), 'R', two(t, t, '(void)(l %s r);' % op)))
        for f in ('saturating_add', 'saturating_sub', 'saturating_mul', 'saturating_div', 'checked_add', 'checked_sub', 'checked_mul', 'checked_div',
                  'strict_add', 'strict_sub', 'strict_mul', 'strict_div', 'widening_add', 'widening_mul',
                  'add<overflow_policy::throw_exception>', 'add<overflow_policy::saturate>', 'add<overflow_policy::checked>', 'add<overflow_policy::overflow_tuple>',
                  'sub<overflow_policy::saturate>', 'mul<overflow_policy::checked>', 'div<overflow_policy::throw_exception>', 'mod<overflow_policy::throw_exception>',
                  'overflowing_mod', 'saturating_mod', 'checked_mod', 'gcd', 'lcm', 'midpoint', 'abs_diff', 'div_ceil', 'ipow'):
            out.append(('FLOATOPS %s %s' % (t, f), 'R', two(t, t, '(void)%s(l, r);' % f)))
        for f in ('overflowing_add', 'overflowing_sub', 'overflowing_mul', 'overflowing_div'):
            out.append(('CTL FLOATOPS %s %s' % (t, f), 'A', two(t, t, '(void)%s(l, r);' % f)))
    for t in ('bf1', 'bd1'):
        for e in ('++a;', 'a++;', '--a;', 'a--;', '(void)(+a);', '(void)(-a);', '(void)(~a);', '(void)(!a);'):
            out.append(('FLOATOPS %s %s' % (t, e), 'R', one(t, e)))
        for op in ('%', '&', '|', '^', '<<', '>>'):
            out.append(('FLOATOPS %s %s' % (t, op), 'R', two(t, t, '(void)(l %s r);' % op)))
        for op in ('%=', '&=', '<<='):
            out.append(('FLOATOPS %s %s' % (t, op), 'R', two(t, t, 'l %s r;' % op)))
        for f in ('overflowing_add', 'saturating_add', 'checked_add', 'sqrt', 'abs', 'fabs', 'isnan'):
            if f in ('sqrt', 'abs', 'fabs', 'isnan'):
                out.append(('FLOATOPS %s %s' % (t, f), 'R', one(t, '(void)%s(a);' % f)))
            else:
                out.append(('FLOATOPS %s %s' % (t, f), 'R', two(t, t, '(void)%s(l, r);' % f)))
    # ---- C.API.SIGNEDBIT.1 and C.SINT.NOSHIFT.1
    for t in ('i8', 'i32', 'i64', 'i128', 'sat_i32', 'strict_i32', 'hi32', 'bi5'):
        out.append(('SIGNEDBIT %s ~' % t, 'R', one(t, '(void)(~a);')))
        for op in ('&', '|', '^', '<<', '>>'):
            out.append(('SIGNEDBIT %s %s' % (t, op), 'R', two(t, t, '(void)(l %s r);' % op)))
        for op in ('&=', '|=', '^=', '<<=', '>>='):
            out.append(('SIGNEDBIT %s %s' % (t, op), 'R', two(t, t, 'l %s r;' % op)))
        for f in ('saturating_shl', 'saturating_shr', 'overflowing_shl', 'overflowing_shr', 'checked_shl', 'checked_shr', 'strict_shl', 'strict_shr',
                  'shl<overflow_policy::throw_exception>', 'shr<overflow_policy::throw_exception>', 'shl<overflow_policy::saturate>', 'shr<overflow_policy::checked>'):
            out.append(('NOSHIFT %s %s' % (t, f), 'R', two(t, t, '(void)%s(l, r);' % f)))
        for f in ('has_single_bit', 'bit_ceil', 'bit_floor', 'bit_width', 'countl_zero', 'countl_one', 'countr_zero', 'countr_one', 'popcount',
                  'isqrt', 'ilog2', 'ilog10', 'is_power_2', 'is_power_10', 'remove_trailing_zeros'):
            out.append(('SIGNEDBITFN %s %s' % (t, f), 'R', one(t, '(void)%s(a);' % f)))
        for f in ('rotl', 'rotr'):
            out.append(('SIGNEDBITFN %s %s' % (t, f), 'R', one(t, '(void)%s(a, 1);' % f)))
    # ---- C.API.UNARYMINUS.1
    for t in ('u8', 'u16', 'u32', 'u64', 'u128', 'sat_u8', 'strict_u8', 'hu8', 'bu10'):
        out.append(('UNARYMINUS -%s' % t, 'R', one(t, '(void)(-a);')))
        out.append(('UNARYMINUS -ref(%s)' % t, 'R', one(t, '(void)(-std::ref(a));')))
        out.append(('UNARYMINUS std::negate<>(%s)' % t, 'R', one(t, '(void)std::negate<>{}(a);')))
        out.append(('CTL UNARYPLUS +%s' % t, 'A' if t != 'bu10' else 'R', one(t, '(void)(+a);')))
    for t in ('i8', 'i32', 'i128', 'sat_i32', 'hi32', 'bi5'):
        out.append(('CTL NEG -%s' % t, 'A', one(t, '(void)(-a);')))
        out.append(('CTL POS +%s' % t, 'A', one(t, '(void)(+a);')))
    # ---- mixed named functions
    mixed_pairs = [('u8','u16'), ('u32','u64'), ('u8','sat_u8'), ('sat_u8','hu8'), ('hu8','h2u8'), ('u32','i32'), ('i8','i16'), ('i32','sat_i32'),
                   ('u8','uint8_t'), ('u8','int'), ('i32','int'), ('bu10','bu20'), ('bu10','u8'), ('bi5','i8'), ('bi5','bi6')]
    fns = ['saturating_add', 'saturating_sub', 'saturating_mul', 'saturating_div', 'saturating_mod',
           'overflowing_add', 'overflowing_mul', 'overflowing_div', 'checked_add', 'checked_sub', 'checked_div', 'checked_mod',
           'strict_add', 'strict_mul', 'widening_add', 'widening_mul',
           'add<overflow_policy::throw_exception>', 'add<overflow_policy::saturate>', 'sub<overflow_policy::checked>', 'mul<overflow_policy::overflow_tuple>',
           'div<overflow_policy::strict>', 'mod<overflow_policy::saturate>', 'add<overflow_policy::widen>',
           'saturating_shl', 'overflowing_shr', 'checked_shl', 'strict_shr', 'shl<overflow_policy::throw_exception>', 'shr<overflow_policy::saturate>',
           'gcd', 'lcm', 'midpoint', 'abs_diff', 'div_ceil', 'next_multiple_of', 'ipow', 'ilog']
    for (a, b) in mixed_pairs:
        for (x, y) in ((a, b), (b, a)):
            for f in fns:
                out.append(('MIXFN %s(%s, %s)' % (f, x, y), 'R', two(x, y, '(void)%s(l, r);' % f)))
    fpairs = [('f32','f64'), ('f32','sat_f32'), ('f32','hf32'), ('f32','float'), ('f64','double'), ('f64','int'), ('f32','i32'), ('f32','bf1')]
    ffns = ['overflowing_add', 'overflowing_sub', 'overflowing_mul', 'overflowing_div', 'atan2', 'pow', 'hypot', 'fmod', 'remainder', 'fdim', 'fmin', 'fmax',
            'copysign', 'nextafter', 'isunordered', 'isgreater', 'isgreaterequal', 'isless', 'islessequal', 'islessgreater']
    for (a, b) in fpairs:
        for (x, y) in ((a, b), (b, a)):
            for f in ffns:
                if x in ('float', 'double', 'int') and y in ('float', 'double', 'int'):
                    continue
                out.append(('MIXFN %s(%s, %s)' % (f, x, y), 'R', two(x, y, '(void)%s(l, r);' % f)))
            out.append(('MIXFN fma(%s, %s, %s)' % (x, x, y), 'R', two(x, y, '(void)fma(l, l, r);')))
            out.append(('MIXFN fma(%s, %s, %s)' % (x, y, x), 'R', two(x, y, '(void)fma(l, r, l);')))
    # controls for named functions
    for f in fns:
        if f in ('ilog',):
            continue
        out.append(('CTL FN %s(u8, u8)' % f, 'A', two('u8', 'u8', '(void)%s(l, r);' % f)))
    for f in ffns:
        out.append(('CTL FN %s(f32, f32)' % f, 'A', two('f32', 'f32', '(void)%s(l, r);' % f)))
    return out
