#!/bin/sh
# jam-suite.sh: run a Boost library's test Jamfile without b2.
#
# Parses LIB/test/Jamfile(.v2) with jam-plan.py (needs python3, host only unless
# --plan is given) and drives the compiler directly against the given library
# root. Writes one sorted line per entry: "<kind> <target> <status>".
# Statuses: pass fail-build fail-run fail-timeout fail-unexpected-compile
#           skipped:<reason>
# Works under dash and busybox sh. See README.md.

set -u
set -f

usage()
{
    cat <<'EOF'
usage: jam-suite.sh --lib-root DIR --boost DIR --out FILE [options]
  --lib-root DIR      library root (include/ src/ test/); required
  --boost DIR         Boost superproject root, appended last as -I; required
  --out FILE          result file; required
  --cxx PATH          compiler (default c++)
  --toolset gcc|clang family for Jamfile conditionals (default: from --version)
  --std N             C++ standard: 03 11 14 17 20 2a ... (default 14)
  --dialect iso|gnu   -std=c++N (default) or -std=gnu++N (enables __float128 literals)
  --opt FLAG          optimization (default -O2; -O3 for the CI floor)
  --jobs N            parallel entries (default: number of CPUs)
  --timeout SEC       per test run (default 120)
  --compile-timeout S per compile or link (default 900)
  --test-lib FILE     prebuilt Boost.Test static library
  --filter REGEX      keep entries whose "kind target" matches (grep -E)
  --extra-flags STR   extra compiler flags (no spaces inside one flag)
  --ndebug            add -DNDEBUG (b2 release does; default: asserts stay on)
  --plan FILE         use a plan made by jam-plan.py (no python needed)
  --plan-only         write the plan to --out and stop
  --target-os OS      darwin or linux (default: uname)
  --work DIR          scratch directory (default: mktemp)
  --log-dir DIR       per-entry logs (default: OUT.logs)
  --note TEXT         extra header line (repeatable)
  --keep-work         keep the scratch directory
EOF
}

LIB=
BOOST=
OUT=
CXX=c++
TOOLSET=
STD=14
DIALECT=iso
OPT=-O2
JOBS=
TMO=120
CTMO=900
TESTLIB=
FILTER=
EXTRA=
NDEBUG=
PLAN=
PLAN_ONLY=
TARGET_OS=
WORK=
LOGDIR=
NOTES=
KEEP=
DEPS="config core assert throw_exception type_traits test charconv random int128 math multiprecision"

while [ $# -gt 0 ]; do
    case $1 in
        --lib-root) LIB=$2; shift 2;;
        --boost) BOOST=$2; shift 2;;
        --out) OUT=$2; shift 2;;
        --cxx) CXX=$2; shift 2;;
        --toolset) TOOLSET=$2; shift 2;;
        --std) STD=$2; shift 2;;
        --opt) OPT=$2; shift 2;;
        --dialect) DIALECT=$2; shift 2;;
        --jobs) JOBS=$2; shift 2;;
        --timeout) TMO=$2; shift 2;;
        --compile-timeout) CTMO=$2; shift 2;;
        --test-lib) TESTLIB=$2; shift 2;;
        --filter) FILTER=$2; shift 2;;
        --extra-flags) EXTRA=$2; shift 2;;
        --ndebug) NDEBUG=-DNDEBUG; shift;;
        --plan) PLAN=$2; shift 2;;
        --plan-only) PLAN_ONLY=1; shift;;
        --target-os) TARGET_OS=$2; shift 2;;
        --work) WORK=$2; shift 2;;
        --log-dir) LOGDIR=$2; shift 2;;
        --note) NOTES="$NOTES
# note: $2"; shift 2;;
        --keep-work) KEEP=1; shift;;
        -h|--help) usage; exit 0;;
        *) echo "jam-suite: unknown option $1" >&2; usage >&2; exit 2;;
    esac
done

if [ -z "$LIB" ] || [ -z "$BOOST" ] || [ -z "$OUT" ]; then
    usage >&2
    exit 2
fi

SELF=$0
case $SELF in /*) ;; *) SELF=$(pwd)/$SELF;; esac
BIN=$(dirname "$SELF")
TAB=$(printf '\t')

if [ -z "$TARGET_OS" ]; then
    case $(uname -s) in
        Darwin) TARGET_OS=darwin;;
        *) TARGET_OS=linux;;
    esac
fi
if [ -z "$TOOLSET" ]; then
    case $("$CXX" --version 2>&1 | head -n 1) in
        *clang*) TOOLSET=clang;;
        *) TOOLSET=gcc;;
    esac
fi
if [ -z "$JOBS" ]; then
    JOBS=$(getconf _NPROCESSORS_ONLN 2>&1)
    case $JOBS in ''|*[!0-9]*) JOBS=4;; esac
fi

if ! : > "$OUT"; then
    echo "jam-suite: cannot write $OUT" >&2
    exit 2
fi

if [ -z "$WORK" ]; then
    WORK=$(mktemp -d "${TMPDIR:-/tmp}/jam-suite.XXXXXX")
fi
mkdir -p "$WORK/claim" "$WORK/res" "$WORK/chk" "$WORK/run"
[ -n "$LOGDIR" ] || LOGDIR=$OUT.logs
: > "$WORK/empty"
ERRF=$WORK/stderr.txt

# ---------------------------------------------------------------- plan
if [ -z "$PLAN" ]; then
    PLAN=$WORK/plan.tsv
    "${PYTHON:-python3}" -I "$BIN/jam-plan.py" --lib-root "$LIB" --boost "$BOOST" \
        --toolset "$TOOLSET" --target-os "$TARGET_OS" --out "$PLAN" || exit 2
fi
if [ -n "$PLAN_ONLY" ]; then
    cp "$PLAN" "$OUT"
    [ -n "$KEEP" ] || rm -rf "$WORK"
    exit 0
fi
mkdir -p "$LOGDIR"

grep -v '^#' "$PLAN" > "$WORK/entries.all"
if [ -n "$FILTER" ]; then
    awk -F'\t' -v re="$FILTER" '($1 " " $2) ~ re' "$WORK/entries.all" > "$WORK/entries.tsv"
else
    cp "$WORK/entries.all" "$WORK/entries.tsv"
fi
TOTAL=$(wc -l < "$WORK/entries.tsv" | tr -d ' ')

# ---------------------------------------------------------------- helpers
TMOBIN=
if command -v timeout > "$WORK/cv.out" 2>&1; then
    TMOBIN=timeout
elif command -v gtimeout > "$WORK/cv.out" 2>&1; then
    TMOBIN=gtimeout
fi

# tmo SEC cmd args: run with a time limit, 124 on timeout.
tmo()
{
    _t=$1
    shift
    if [ -n "$TMOBIN" ]; then
        "$TMOBIN" -k 10 "$_t" "$@" < "$WORK/empty"
        return $?
    fi
    "$@" < "$WORK/empty" &
    _pid=$!
    ( sleep "$_t"; kill -9 "$_pid" ) &
    _wd=$!
    wait "$_pid"
    _rc=$?
    kill "$_wd" >> "$ERRF" 2>&1
    [ "$_rc" -eq 137 ] && _rc=124
    return $_rc
}

PTHREAD=
if [ "$TARGET_OS" = linux ]; then
    PTHREAD=-pthread
fi
if [ "$DIALECT" = gnu ]; then
    STDF=-std=gnu++$STD
else
    STDF=-std=c++$STD
fi
BASEF="$STDF $OPT $PTHREAD $NDEBUG"

# expand_ids MODE TOKENS: expand ?ID, @libut, @boosttest, @LIB@ tokens.
# MODE f gives compile flags, l gives link inputs.
expand_ids()
{
    _mode=$1
    shift
    _out=
    for _t in $*; do
        case $_t in
            -) ;;
            '?'*)
                _id=${_t#?}
                _v=
                if [ -f "$WORK/chk/ctb.$_id.$_mode" ]; then
                    read -r _v < "$WORK/chk/ctb.$_id.$_mode"
                fi
                [ "$_v" = - ] && _v=
                _out="$_out $_v";;
            @libut) [ "$_mode" = l ] && _out="$_out $WORK/libut.a";;
            @boosttest) [ "$_mode" = l ] && _out="$_out $TESTLIB";;
            *@LIB@*) _out="$_out ${_t%%@LIB@*}$LIB${_t#*@LIB@}";;
            *) _out="$_out $_t";;
        esac
    done
    printf '%s' "$_out"
}

# ---------------------------------------------------------------- checks
CHKLOG=$LOGDIR/_checks.log
: > "$CHKLOG"

# Feature checks: compile config/checks/test_case.cpp with the define.
grep "^#feature${TAB}" "$PLAN" | while IFS=$TAB read -r _ name def; do
    echo "== feature $name ($def)" >> "$CHKLOG"
    if $CXX $STDF -I"$BOOST" -fsyntax-only -D"$def" \
        "$BOOST/libs/config/checks/test_case.cpp" >> "$CHKLOG" 2>&1 < "$WORK/empty"; then
        echo yes > "$WORK/chk/feat.$name"
    else
        echo no > "$WORK/chk/feat.$name"
    fi
done

# check-target-builds checks: build the exe, record flags and libs to use.
grep "^#ctb${TAB}" "$PLAN" | while IFS=$TAB read -r _ id src libs yf yl nf nl; do
    echo "== ctb $id ($src)" >> "$CHKLOG"
    [ "$libs" = - ] && libs=
    if $CXX $STDF $OPT -I"$LIB/include" -I"$BOOST" "$LIB/$src" $libs \
        -o "$WORK/chk/ctb.$id.exe" >> "$CHKLOG" 2>&1 < "$WORK/empty"; then
        echo "$yf" > "$WORK/chk/ctb.$id.f"
        echo "$yl" > "$WORK/chk/ctb.$id.l"
        echo yes > "$WORK/chk/ctb.$id.res"
    else
        echo "$nf" > "$WORK/chk/ctb.$id.f"
        echo "$nl" > "$WORK/chk/ctb.$id.l"
        echo no > "$WORK/chk/ctb.$id.res"
    fi
done

feature_ok()
{
    _r=
    [ -f "$WORK/chk/feat.$1" ] && read -r _r < "$WORK/chk/feat.$1"
    [ "$_r" = yes ]
}

# Library under test: build its sources once into a static library.
LIBUT_STATE=none
LIBUT_LINE=$(grep "^#libut${TAB}" "$PLAN" | head -n 1)
if [ -n "$LIBUT_LINE" ]; then
    LIBUT_STATE=ok
    OLDIFS=$IFS
    IFS=$TAB
    set -- $LIBUT_LINE
    IFS=$OLDIFS
    lu_name=$2
    lu_srcs=$3
    lu_flags=$4
    lu_reqs=$6
    : > "$LOGDIR/_libut.log"
    if [ "$lu_reqs" != - ]; then
        for f in $(echo "$lu_reqs" | tr ',' ' '); do
            if ! feature_ok "$f"; then
                LIBUT_STATE="unavailable:requires-$f"
                echo "libut requires $f: not met" >> "$LOGDIR/_libut.log"
            fi
        done
    fi
    if [ "$LIBUT_STATE" = ok ]; then
        [ "$lu_flags" = - ] && lu_flags=
        lu_flags=$(expand_ids f $lu_flags)
        objs=
        n=0
        for s in $lu_srcs; do
            n=$((n + 1))
            o=$WORK/libut_$n.o
            echo "$ $CXX $BASEF -I$LIB/include $lu_flags $EXTRA -I$BOOST -c $LIB/$s" >> "$LOGDIR/_libut.log"
            if ! tmo "$CTMO" $CXX $BASEF -I"$LIB/include" $lu_flags $EXTRA -I"$BOOST" \
                -c "$LIB/$s" -o "$o" >> "$LOGDIR/_libut.log" 2>&1; then
                LIBUT_STATE="failed:build"
            fi
            objs="$objs $o"
        done
        if [ "$LIBUT_STATE" = ok ]; then
            rm -f "$WORK/libut.a"
            ar rcs "$WORK/libut.a" $objs >> "$LOGDIR/_libut.log" 2>&1 || LIBUT_STATE="failed:ar"
        fi
    fi
fi

# ---------------------------------------------------------------- entries
MISSING_PAT='No such file or directory|file not found|unrecognized (command|command-line) option|unknown argument|cannot find -l|library not found|unsupported option|Permission denied'

# do_entry: sets RES for one plan line (variables kind target ... are set).
do_entry()
{
    RES=
    if [ "$skip" != - ]; then
        RES="skipped:$skip"
        return
    fi
    case $variant in
        release) [ "$OPT" = -O0 ] && { RES="skipped:variant-release-only"; return; };;
        debug) [ "$OPT" != -O0 ] && { RES="skipped:variant-debug-only"; return; };;
    esac
    if [ "$reqs" != - ]; then
        for f in $(echo "$reqs" | tr ',' ' '); do
            if ! feature_ok "$f"; then
                RES="skipped:requires-$f"
                return
            fi
        done
    fi
    case " $links " in
        *" @libut "*)
            if [ "$LIBUT_STATE" != ok ]; then
                RES="skipped:libut-$LIBUT_STATE"
                return
            fi;;
    esac
    case " $links " in
        *" @boosttest "*)
            if [ -z "$TESTLIB" ] || [ ! -f "$TESTLIB" ]; then
                RES="skipped:no-boost-test-lib"
                return
            fi;;
    esac
    safe=$(printf '%s' "$target" | tr '/#' '__')
    log=$LOGDIR/$safe.log
    wd=$WORK/run/$safe
    mkdir -p "$wd"
    : > "$log"
    eflags=$(expand_ids f $flags)
    elinks=$(expand_ids l $links)
    [ "$args" = - ] && args=
    absrc=
    for s in $srcs; do
        if [ ! -f "$LIB/$s" ]; then
            echo "missing source $LIB/$s" >> "$log"
            RES=fail-build
            return
        fi
        absrc="$absrc $LIB/$s"
    done
    if [ "$inputs" != - ]; then
        for f in $inputs; do
            [ -f "$LIB/test/$f" ] && cp "$LIB/test/$f" "$wd/"
        done
    fi
    cmdf="$CXX $BASEF -I$LIB/include $eflags $EXTRA -I$BOOST"
    case $kind in
        compile|compile-fail)
            echo "$ $cmdf -c$absrc" >> "$log"
            ( cd "$wd" && tmo "$CTMO" $cmdf -c $absrc ) >> "$log" 2>&1
            rc=$?;;
        *)
            echo "$ $cmdf$absrc $elinks" >> "$log"
            ( cd "$wd" && tmo "$CTMO" $cmdf $absrc $elinks -o "$wd/x.exe" ) >> "$log" 2>&1
            rc=$?;;
    esac
    case $kind in
        compile)
            if [ $rc -eq 0 ]; then RES=pass
            elif [ $rc -eq 124 ]; then RES=fail-timeout
            else RES=fail-build; fi;;
        compile-fail|link-fail)
            if [ $rc -eq 0 ]; then
                RES=fail-unexpected-compile
            elif [ $rc -eq 124 ]; then
                RES=fail-timeout
            elif grep -v '^\$ ' "$log" | grep -q -E "$MISSING_PAT"; then
                echo "harness failure, not a compile error (see log)" >> "$log"
                RES=fail-build
            elif ! grep -v '^\$ ' "$log" | grep -q -E 'error:|Error:|undefined reference|Undefined symbols|ld returned'; then
                echo "no compiler error in output" >> "$log"
                RES=fail-build
            else
                RES=pass
            fi;;
        link)
            if [ $rc -eq 0 ]; then RES=pass
            elif [ $rc -eq 124 ]; then RES=fail-timeout
            else RES=fail-build; fi;;
        run|run-fail)
            if [ $rc -eq 124 ]; then
                RES=fail-timeout
            elif [ $rc -ne 0 ]; then
                RES=fail-build
            else
                echo "$ ./x.exe $args" >> "$log"
                ( cd "$wd" && tmo "$TMO" "$wd/x.exe" $args ) >> "$log" 2>&1
                rc=$?
                if [ "$kind" = run ]; then
                    if [ $rc -eq 0 ]; then RES=pass
                    elif [ $rc -eq 124 ]; then RES=fail-timeout
                    else RES=fail-run; fi
                else
                    if [ $rc -eq 0 ]; then RES=fail-run
                    elif [ $rc -eq 124 ]; then RES=fail-timeout
                    else RES=pass; fi
                fi
                echo "exit status $rc" >> "$log"
            fi;;
        *) RES="skipped:kind-$kind";;
    esac
    rm -rf "$wd"
}

worker()
{
    i=0
    while IFS=$TAB read -r kind target skip srcs flags links reqs variant args inputs; do
        i=$((i + 1))
        mkdir "$WORK/claim/$i" >> "$ERRF" 2>&1 || continue
        do_entry
        printf '%s %s %s\n' "$kind" "$target" "$RES" > "$WORK/res/$i"
        echo "[$i/$TOTAL] $RES $kind $target"
    done < "$WORK/entries.tsv"
}

echo "jam-suite: $TOTAL entries, jobs $JOBS, $CXX $STDF $OPT, libut $LIBUT_STATE"
w=0
while [ $w -lt "$JOBS" ]; do
    worker &
    w=$((w + 1))
done
wait

# ---------------------------------------------------------------- output
{
    echo "# jam-suite results"
    echo "# lib-root: $LIB"
    echo "# lib-rev: $(git -C "$LIB" rev-parse --short HEAD 2>>"$ERRF" || echo unknown)"
    echo "# jamfile: $(grep "^#jamfile${TAB}" "$PLAN" | cut -f2)"
    echo "# compiler: $CXX ($("$CXX" --version 2>&1 | head -n 1))"
    echo "# toolset: $TOOLSET target-os: $TARGET_OS"
    echo "# flags: $STDF $OPT $PTHREAD $NDEBUG $EXTRA"
    echo "# timeouts: run $TMO s, compile $CTMO s"
    echo "# libut: $LIBUT_STATE"
    echo "# entries: $TOTAL"
    for d in $DEPS; do
        if [ -d "$BOOST/libs/$d" ]; then
            r=$(git -C "$BOOST/libs/$d" rev-parse --short HEAD 2>>"$ERRF" || echo unknown)
            m=$(git -C "$BOOST/libs/$d" status --porcelain --untracked-files=no 2>>"$ERRF" | wc -l | tr -d ' ')
            [ "$r" = unknown ] || echo "# dep: $d $r modified-files=$m"
        fi
    done
    [ -n "$NOTES" ] && printf '%s\n' "$NOTES" | sed '/^$/d'
    find "$WORK/res" -type f -exec cat {} + | LC_ALL=C sort
} > "$OUT"

pass=$(grep -c ' pass$' "$OUT")
fail=$(grep -c ' fail-' "$OUT")
skipped=$(grep -c ' skipped:' "$OUT")
echo "jam-suite: pass $pass fail $fail skipped $skipped of $TOTAL -> $OUT"
if [ "$skipped" -gt 0 ]; then
    echo "skip list:"
    grep ' skipped:' "$OUT" | sed 's/^/  /'
fi
if [ "$fail" -gt 0 ]; then
    echo "failures:"
    grep ' fail-' "$OUT" | sed 's/^/  /'
fi
[ -n "$KEEP" ] || rm -rf "$WORK"
exit 0
