#!/usr/bin/env python3
# genscale.py <n_funcs> <n_ops_per_func> <where>: a TU with n_funcs functions, each with n_ops
# runtime operations, and the page's examples placed either in their own functions ("own") or at
# the end of the last big function ("tail").
import sys
nf, nops, where = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
out = ["#include <boost/safe_numbers.hpp>\n#include <cstdint>\nusing namespace boost::safe_numbers;\n"]
for f in range(nf):
    out.append("u32 work%d(u32 a, u32 b, u32 c, i32 x, i32 y)\n{\n    u32 acc {a};\n    i32 s {x};\n" % f)
    for i in range(nops):
        k = i % 6
        if k == 0: out.append("    acc = acc + b;\n")
        elif k == 1: out.append("    acc = acc / c;\n")
        elif k == 2: out.append("    acc = acc * b;\n")
        elif k == 3: out.append("    acc = acc - a;\n")
        elif k == 4: out.append("    s = s + y;\n")
        else: out.append("    s = s / y;\n")
    if where == "tail" and f == nf - 1:
        out.append("#if SN_BAD == 1\n    acc = acc + u32{10} / u32{0};\n#elif SN_BAD == 2\n    acc = acc + (u32{4000000000} + u32{4000000000});\n#elif SN_BAD == 3\n    acc = acc + (u32{1} << u32{40});\n#elif SN_BAD == 4\n    s = s + i32{INT32_MIN} / i32{-1};\n#elif SN_BAD == 5\n    s = s + i32{10} / i32{0};\n#endif\n")
    out.append("    return s > i32{0} ? acc : a;\n}\n")
if where == "own":
    out.append("#if SN_BAD == 1\nu32 bad() { return u32{10} / u32{0}; }\n#elif SN_BAD == 2\nu32 bad() { return u32{4000000000} + u32{4000000000}; }\n#elif SN_BAD == 3\nu32 bad() { return u32{1} << u32{40}; }\n#elif SN_BAD == 4\ni32 bad() { return i32{INT32_MIN} / i32{-1}; }\n#elif SN_BAD == 5\ni32 bad() { return i32{10} / i32{0}; }\n#endif\n")
out.append("int main() { return 0; }\n")
sys.stdout.write("".join(out))
