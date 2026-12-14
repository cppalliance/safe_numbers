#!/bin/sh
# Regenerates min-table.txt and min-controls.txt for L04-F1-03. Run from the repo root:
#   sh review/verdicts/L04-F1-03/min-all.sh
V=$(dirname "$0")
forms="FORM_CONSTEXPR_DIV FORM_CONSTEXPR_MOD FORM_RUNTIME_DIV FORM_RUNTIME_MOD FORM_LITERAL_DIVISOR FORM_RUNTIME_OPERANDS FORM_NONZERO"
zero_forms="FORM_CONSTEXPR_DIV FORM_CONSTEXPR_MOD FORM_RUNTIME_DIV FORM_RUNTIME_MOD FORM_LITERAL_DIVISOR"

{
echo "# min.cpp, basic_i32<wrapping_handler> ('-' = default type). Labels: see min.sh header."
echo "# Contract: every row is 'ok'. BUILD-FAIL rows are the violation."
for cfg in gcc-O2 clang-O2; do
    for form in $forms; do
        for macro in on off; do
            sh "$V/min.sh" $cfg $macro - $form 2>/dev/null
        done
    done
done
} > "$V/min-table.txt"

{
echo "# Controls for min.cpp. Labels: see min.sh header."
echo "# gcc-ca defines the macro itself, so its rows read macro=on(config)."
echo "# TYPE_THROWING_I32 is plain i32 (throw_exception). Its rows are expected outcomes, not violations:"
echo "#   macro on:  BUILD-FAIL is the C.CA.DIAG.1 diagnostic (proves the macro is live);"
echo "#   macro off: FORM_CONSTEXPR_DIV is the usual constant-evaluation error, and FORM_RUNTIME_DIV"
echo "#              is TERMINATED by the uncaught std::domain_error the throwing policy promises."
echo "## unsigned twin, macro on: contract and observed are 'ok'"
for cfg in gcc-O2 clang-O2; do
    for form in $zero_forms; do
        sh "$V/min.sh" $cfg on TYPE_U32 $form 2>/dev/null
    done
done
echo "## other signed widths, macro on: contract is 'ok'"
for cfg in gcc-O2 clang-O2; do
    for t in TYPE_I8 TYPE_I64 TYPE_I128; do
        for form in FORM_CONSTEXPR_DIV FORM_RUNTIME_DIV FORM_RUNTIME_MOD; do
            sh "$V/min.sh" $cfg on $t $form 2>/dev/null
        done
    done
done
echo "## liveness control, plain i32"
for cfg in gcc-O2 clang-O2; do
    for form in FORM_CONSTEXPR_DIV FORM_RUNTIME_DIV; do
        for macro in on off; do
            sh "$V/min.sh" $cfg $macro TYPE_THROWING_I32 $form 2>/dev/null
        done
    done
done
echo "## -O0 with the macro on (feature inert by C.CA.SCOPE.1): contract and observed are 'ok'"
for cfg in gcc-O0 clang-O0; do
    for form in $forms; do
        sh "$V/min.sh" $cfg on - $form 2>/dev/null
    done
done
echo "## gcc-ca config (macro from the config), signed handler type: contract is 'ok'"
for form in $zero_forms; do
    sh "$V/min.sh" gcc-ca off - $form 2>/dev/null
done
} > "$V/min-controls.txt"
