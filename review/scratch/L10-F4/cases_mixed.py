# Mixed-type operator matrix: every case must be rejected. Controls (same type) must be accepted.
T = {
 'u8': 'u8{std::uint8_t{1}}', 'u16': 'u16{std::uint16_t{1}}', 'u32': 'u32{1U}', 'u64': 'u64{std::uint64_t{1}}', 'u128': 'u128{boost::int128::uint128{1U}}',
 'i8': 'i8{std::int8_t{1}}', 'i16': 'i16{std::int16_t{1}}', 'i32': 'i32{1}', 'i64': 'i64{std::int64_t{1}}', 'i128': 'i128{boost::int128::int128{1}}',
 'f32': 'f32{1.0F}', 'f64': 'f64{1.0}',
 'sat_u8': 'sat_u8{std::uint8_t{1}}', 'strict_u8': 'strict_u8{std::uint8_t{1}}', 'hu8': 'hu8{std::uint8_t{1}}', 'h2u8': 'h2u8{std::uint8_t{1}}',
 'sat_i32': 'sat_i32{1}', 'strict_i32': 'strict_i32{1}', 'hi32': 'hi32{1}', 'sat_u32': 'sat_u32{1U}',
 'sat_f32': 'sat_f32{1.0F}', 'hf32': 'hf32{1.0F}',
 'bu10': 'bu10{std::uint8_t{1}}', 'bu20': 'bu20{std::uint8_t{1}}', 'bul10': 'bul10{std::uint8_t{1}}',
 'bi5': 'bi5{std::int8_t{1}}', 'bi6': 'bi6{std::int8_t{1}}',
 'bf1': 'bf1{1.0F}', 'bf2': 'bf2{1.0F}', 'bd1': 'bd1{1.0}',
 'int': '1', 'unsigned': '1U', 'uint8_t': 'std::uint8_t{1}', 'int32_t': 'std::int32_t{1}', 'float': '1.0F', 'double': '1.0', 'bool': 'true',
}
PAIRS = [
 ('u8','u16'), ('u32','u64'), ('u64','u128'), ('u8','u128'), ('i8','i16'), ('i32','i64'), ('i64','i128'), ('f32','f64'),
 ('u8','sat_u8'), ('sat_u8','strict_u8'), ('u8','hu8'), ('hu8','h2u8'), ('sat_u8','hu8'), ('i32','sat_i32'), ('sat_i32','strict_i32'), ('i32','hi32'),
 ('f32','sat_f32'), ('f32','hf32'),
 ('u32','i32'), ('u8','i8'), ('u64','i64'), ('u128','i128'), ('sat_u32','sat_i32'),
 ('u32','f32'), ('i32','f32'), ('u64','f64'), ('i64','f64'),
 ('bu10','bu20'), ('bu10','u8'), ('bu10','bul10'), ('bu10','bi5'), ('bu10','sat_u8'),
 ('bi5','i8'), ('bi5','bi6'), ('bi5','sat_i32'),
 ('bf1','f32'), ('bf1','bf2'), ('bf1','bd1'), ('bf1','sat_f32'), ('bd1','f64'),
 ('u8','int'), ('u8','uint8_t'), ('u32','unsigned'), ('i32','int'), ('i32','int32_t'), ('f32','float'), ('f64','double'), ('f32','double'),
 ('bu10','uint8_t'), ('bu10','int'), ('bi5','int'), ('bf1','float'), ('u8','bool'), ('i32','bool'), ('sat_u8','uint8_t'), ('hu8','uint8_t'),
]
BIN = ['+','-','*','/','%','==','!=','<','<=','>','>=','<=>','&','|','^','<<','>>']
ASG = ['=','+=','-=','*=','/=','%=','&=','|=','^=','<<=','>>=']
def cases():
    out = []
    for (a, b) in PAIRS:
        for (x, y) in ((a, b), (b, a)):
            for op in BIN:
                code = 'void test()\n{\n    auto l {%s};\n    auto r {%s};\n    (void)(l %s r);\n}\n' % (T[x], T[y], op)
                out.append(('%s %s %s' % (x, op, y), 'R', code))
            for op in ASG:
                if x in ('int','unsigned','uint8_t','int32_t','float','double','bool'):
                    # builtin on the left: only plain compound forms make sense, still must reject
                    pass
                code = 'void test()\n{\n    auto l {%s};\n    auto r {%s};\n    l %s r;\n}\n' % (T[x], T[y], op)
                out.append(('%s %s %s' % (x, op, y), 'R', code))
    # controls: same type
    ctl = {
      'u8': BIN + ASG, 'u128': BIN + ASG, 'sat_u8': BIN + ASG, 'hu8': BIN + ASG,
      'i32': ['+','-','*','/','%','==','!=','<','<=','>','>=','<=>','=','+=','-=','*=','/=','%='],
      'i128': ['+','-','*','/','%','==','<','<=>','=','+=','%='],
      'hi32': ['+','-','*','/','%','==','<','<=>','=','+=','%='],
      'f32': ['+','-','*','/','==','!=','<','<=','>','>=','<=>','='],
      'sat_f32': ['+','-','*','/','==','<','<=>','='],
      'hf32': ['+','-','*','/','==','<','<=>','='],
      'bu10': ['+','-','*','/','%','==','!=','<','<=','>','>=','<=>','=','+=','-=','*=','/='],
      'bi5': ['+','-','*','/','%','==','!=','<','<=','>','>=','<=>','=','+=','-=','*=','/='],
      'bf1': ['+','-','*','/','==','!=','<','<=','>','>=','<=>','=','+=','-=','*=','/='],
    }
    for t, ops in ctl.items():
        for op in ops:
            if op.endswith('=') and op not in ('==','!=','<=','>='):
                code = 'void test()\n{\n    auto l {%s};\n    auto r {%s};\n    l %s r;\n}\n' % (T[t], T[t], op)
            else:
                code = 'void test()\n{\n    auto l {%s};\n    auto r {%s};\n    (void)(l %s r);\n}\n' % (T[t], T[t], op)
            out.append(('CTL %s %s %s' % (t, op, t), 'A', code))
    return out
