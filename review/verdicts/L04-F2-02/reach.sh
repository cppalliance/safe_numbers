#!/bin/sh
# L04-F2-02 reach probe. Run from the repo root. For each cmath value call below, builds
# "constexpr auto r {<call>};" with GCC and -std=c++26 and reports whether the library's
# constant-evaluated throw is reached (GCC prints the what() text) or GCC rejects the call earlier.
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L04-F2-02-reach.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
probe() {
    f="$out/p$(echo "$1" | cksum | cut -d' ' -f1).cpp"
    cat > "$f" <<SRC
#include <boost/safe_numbers.hpp>
#include <limits>
using namespace boost::safe_numbers;
constexpr double mx {std::numeric_limits<double>::max()};
constexpr double inf {std::numeric_limits<double>::infinity()};
constexpr double qnan {std::numeric_limits<double>::quiet_NaN()};
constexpr auto r {$1};
int main() { return 0; }
SRC
    res=$(review/harness/bin/sn-cxx gcc-O2 "$f" -o "$f.out" -std=c++26 2>&1 |
          grep -m 1 -o "what()': '.*'\|is not a constant expression\|called in a constant expression\|error: .*")
    printf '%-40s %s\n' "$1" "${res:-compiles (no error)}"
}
for fn in sin cos tan asin acos atan sinh cosh tanh asinh acosh atanh exp exp2 expm1 log log2 log10 \
          log1p logb sqrt cbrt erf erfc tgamma lgamma floor ceil trunc round nearbyint rint abs fabs; do
    probe "$fn(f64{inf})"
    probe "$fn(f64{qnan})"
done
for fn in atan2 pow hypot fmod remainder fdim fmin fmax copysign nextafter; do
    probe "$fn(f64{inf}, f64{inf})"
    probe "$fn(f64{qnan}, f64{1.0})"
done
# Exceptional results from finite arguments
for call in "pow(f64{2.0}, f64{2000.0})" "pow(f64{0.0}, f64{-1.0})" "exp(f64{1000.0})" "sqrt(f64{-1.0})" \
            "log(f64{0.0})" "log(f64{-1.0})" "tgamma(f64{0.0})" "hypot(f64{mx}, f64{mx})" \
            "sinh(f64{1000.0})" "fma(f64{mx}, f64{2.0}, f64{0.0})" "fdim(f64{mx}, f64{-mx})" \
            "fmod(f64{1.0}, f64{0.0})" "acos(f64{2.0})" "atanh(f64{1.0})" "nextafter(f64{mx}, f64{inf})" \
            "logb(f64{0.0})"; do
    probe "$call"
done
# Finite results: these must compile
for call in "logb(f64{8.0})" "nextafter(f64{1.0}, f64{inf})" "copysign(f64{1.0}, f64{-inf})"; do
    probe "$call"
done
