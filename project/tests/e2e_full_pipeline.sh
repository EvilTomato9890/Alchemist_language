#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$repo_root"

mkdir -p build/bin

run_case() {
    local case_name="$1"
    local input_file="build/bin/${case_name}.alc"
    local out_asm="build/bin/${case_name}.asm"
    local out_front="build/bin/${case_name}_frontend.ast"
    local out_mid="build/bin/${case_name}_midend.ast"
    local expected_1="$2"
    local expected_2="$3"

    cat > "$input_file"

    ./build/bin/alchemist "$input_file" "$out_asm" "$out_front" "$out_mid"

    test -s "$out_asm"
    grep -qi "hlt" "$out_asm"
    grep -q "$expected_1" "$out_asm"
    grep -q "$expected_2" "$out_asm"
    echo "[e2e] ${case_name}: OK"
}

run_case "e2e_basic_math_if" "ADD" "OUT" <<'SRC'
func main(a, b) {
    x = a + b;
    if (x) { print(x); };
    return x;
};
SRC

run_case "e2e_scope_shadowing" "PUSHM \[CX\]" "RET" <<'SRC'
func main(a) {
    x = a;
    {
        x = x + 1;
        print(x);
    };
    return x;
};
SRC

run_case "e2e_nested_if_compare" "JE :iftrue_" "OUT" <<'SRC'
func main(a, b) {
    if (a < b) {
        if (a <= b) { print(a); };
    };
    return a;
};
SRC

echo "E2E pipeline tests passed"
