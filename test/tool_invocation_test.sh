#!/bin/sh
#
# Check driver arguments and the unit scope of m6809 string labels.

set -eu

nuocc=$1
source_dir=$2
system_path=$PATH
work_dir=$(mktemp -d "${TMPDIR:-/tmp}/nuocc-tool-test.XXXXXX")
trap 'rm -rf "$work_dir"' EXIT
trap 'exit 1' HUP INT TERM

tool_dir="$work_dir/tools '; \$HOME \`marker\`"
mkdir "$tool_dir"

fake_cpp=$tool_dir/cpp
cat > "$fake_cpp" <<'SCRIPT'
#!/bin/sh
[ -z "${NUOCC_CPP_LOG:-}" ] || printf '%s\n' "$@" > "$NUOCC_CPP_LOG"
if [ "${NUOCC_CPP_EXIT:-0}" -ne 0 ]; then
    exit "$NUOCC_CPP_EXIT"
fi
if [ -n "${NUOCC_CPP_FILE:-}" ]; then
    cat "$NUOCC_CPP_FILE"
    exit 0
fi
printf 'int main() { return(0); }\n'
SCRIPT

fake_cc=$tool_dir/cc
cat > "$fake_cc" <<'SCRIPT'
#!/bin/sh
[ -z "${NUOCC_CC_LOG:-}" ] || printf '%s\n' "$@" > "$NUOCC_CC_LOG"
output=
compile=false
while [ "$#" -gt 0 ]; do
    if [ "$1" = "-c" ]; then
        compile=true
    elif [ "$1" = "-o" ]; then
        shift
        output=$1
    fi
    shift
done
[ -z "$output" ] || : > "$output"
if [ "${NUOCC_CC_FAIL_LINK:-0}" -ne 0 ] && [ "$compile" = false ]; then
    exit 7
fi
exit "${NUOCC_CC_EXIT:-0}"
SCRIPT

fake_qbe=$tool_dir/qbe
cat > "$fake_qbe" <<'SCRIPT'
#!/bin/sh
[ -z "${NUOCC_QBE_LOG:-}" ] || printf '%s\n' "$@" > "$NUOCC_QBE_LOG"
while [ "$#" -gt 0 ]; do
    if [ "$1" = "-o" ]; then
        shift
        : > "$1"
        exit "${NUOCC_QBE_EXIT:-0}"
    fi
    shift
done
exit 1
SCRIPT

fake_lwasm=$tool_dir/lwasm
cat > "$fake_lwasm" <<'SCRIPT'
#!/bin/sh
printf '%s\n' "$@" > "$NUOCC_LWASM_LOG"
output=
while [ "$#" -gt 0 ]; do
    if [ "$1" = "-o" ]; then
        shift
        output=$1
    fi
    shift
done
if [ "${NUOCC_LWASM_EXIT:-0}" -ne 0 ]; then
    exit "$NUOCC_LWASM_EXIT"
fi
tee "$NUOCC_LWASM_STDIN" > "$output"
SCRIPT
chmod 700 "$fake_cpp" "$fake_cc" "$fake_qbe" "$fake_lwasm"

target=$("$nuocc" --target)
if [ -z "$target" ]; then
    echo "the compiler reported an empty target" >&2
    exit 1
fi
code_suffix=$("$nuocc" --code-suffix)
case $target in
    qbe) expected_suffix=.q ;;
    *)   expected_suffix=.s ;;
esac
if [ "$code_suffix" != "$expected_suffix" ]; then
    echo "the compiler reported an unexpected code suffix" >&2
    exit 1
fi
stem="source '; \$HOME \`marker\`"
source=$work_dir/$stem.c
printf 'int main() { return(0); }\n' > "$source"
cpp_log=$work_dir/cpp-arguments
expected=$work_dir/expected
case $target in
    m6809) pointer_size=2 ;;
    *)     pointer_size=8 ;;
esac
printf '%s\n' '-nostdinc' "-I$source_dir/lib/include" \
    "-DNUOCC_POINTER_SIZE=$pointer_size" "$source" > "$expected"

(
    cd "$work_dir"
    PATH="$tool_dir:$PATH" NUOCC_CPP_LOG="$cpp_log" \
        "$nuocc" -S "$source"
)
cmp -s "$expected" "$cpp_log" || {
    echo "the preprocessor received different arguments" >&2
    exit 1
}

if (
    cd "$work_dir"
    PATH="$tool_dir:$PATH" NUOCC_CPP_LOG="$cpp_log" \
        NUOCC_CPP_EXIT=9 "$nuocc" -S "$source"
) >/dev/null 2>&1; then
    echo "a preprocessor failure was accepted" >&2
    exit 1
fi

preserved=$work_dir/$stem$code_suffix
printf 'keep this file\n' > "$preserved"
if (
    cd "$work_dir"
    PATH="$tool_dir:$PATH" NUOCC_CPP_LOG="$cpp_log" \
        NUOCC_CPP_EXIT=9 "$nuocc" -S "$source"
) >/dev/null 2>&1; then
    echo "a preprocessor failure was accepted" >&2
    exit 1
fi
if [ "$(cat "$preserved")" != "keep this file" ]; then
    echo "a preexisting output file was removed" >&2
    exit 1
fi

frontend_failure_dir=$work_dir/frontend-failure
frontend_failure_source=$frontend_failure_dir/member_whole_value.c
mkdir "$frontend_failure_dir"
cat > "$frontend_failure_source" <<'SOURCE'
struct inner { int x; };
struct outer { struct inner child; };
int main() { struct outer value; value.child; return(0); }
SOURCE
if (
    cd "$frontend_failure_dir"
    PATH="$tool_dir:$PATH" NUOCC_CPP_FILE="$frontend_failure_source" \
        "$nuocc" -S "$frontend_failure_source"
) >/dev/null 2>&1; then
    echo "a code generation failure was accepted" >&2
    exit 1
fi
if [ -e "$frontend_failure_dir/member_whole_value$code_suffix" ]; then
    echo "a code generation failure left partial output behind" >&2
    exit 1
fi

if (
    cd "$work_dir"
    PATH="$tool_dir:$PATH" "$nuocc" -o
) >/dev/null 2>&1; then
    echo "-o without a value was accepted" >&2
    exit 1
fi
if (
    cd "$work_dir"
    PATH="$tool_dir:$PATH" "$nuocc" -o -c "$source"
) >/dev/null 2>&1; then
    echo "-o consumed another option as its value" >&2
    exit 1
fi

missing_output=$work_dir/missing/program
if (
    cd "$work_dir"
    PATH="$tool_dir:$PATH" "$nuocc" -o "$missing_output" "$source"
) >/dev/null 2>&1; then
    echo "an output in a missing directory was accepted" >&2
    exit 1
fi
if [ -e "$work_dir/missing" ]; then
    echo "the compiler created a missing output directory" >&2
    exit 1
fi

attached_output=$work_dir/attached-program
(
    cd "$work_dir"
    PATH="$tool_dir:$PATH" CC="\"$fake_cc\"" \
        NUOCC_LWASM_LOG="$work_dir/attached-lwasm-arguments" \
        NUOCC_LWASM_STDIN="$work_dir/attached-lwasm-input" \
        "$nuocc" -o"$attached_output" "$source"
)
long_output=$work_dir/long-program
(
    cd "$work_dir"
    PATH="$tool_dir:$PATH" CC="\"$fake_cc\"" \
        NUOCC_LWASM_LOG="$work_dir/long-lwasm-arguments" \
        NUOCC_LWASM_STDIN="$work_dir/long-lwasm-input" \
        "$nuocc" "--output=$long_output" "$source"
)

leading_source=$work_dir/-leading.c
printf 'int main() { return(0); }\n' > "$leading_source"
(
    cd "$work_dir"
    PATH="$tool_dir:$PATH" "$nuocc" -S -- -leading.c
)
if [ ! -f "$work_dir/-leading$code_suffix" ]; then
    echo "-- did not allow an input file beginning with a dash" >&2
    exit 1
fi

mkdir "$work_dir/first" "$work_dir/second"
printf 'int first() { return(1); }\n' > "$work_dir/first/same.c"
printf 'int second() { return(2); }\n' > "$work_dir/second/same.c"
(
    cd "$work_dir"
    PATH="$tool_dir:$PATH" "$nuocc" -S first/same.c second/same.c
)
if [ ! -f "$work_dir/first/same$code_suffix" ] ||
   [ ! -f "$work_dir/second/same$code_suffix" ] ||
   [ -e "$work_dir/same$code_suffix" ]; then
    echo "same-named inputs did not keep their directories" >&2
    exit 1
fi

alias_source=$work_dir/alias-output.c
alias_output=./alias-output$code_suffix
printf 'int main() { return(0); }\n' > "$alias_source"
(
    cd "$work_dir"
    PATH="$tool_dir:$PATH" CC="\"$fake_cc\"" \
        NUOCC_CC_LOG="$work_dir/alias-cc-arguments" \
        NUOCC_QBE_LOG="$work_dir/alias-qbe-arguments" \
        NUOCC_LWASM_LOG="$work_dir/alias-lwasm-arguments" \
        NUOCC_LWASM_STDIN="$work_dir/alias-lwasm-input" \
        "$nuocc" -o "$alias_output" "$alias_source"
)
if [ ! -f "$work_dir/alias-output$code_suffix" ]; then
    echo "an aliased final output was removed" >&2
    exit 1
fi

if [ "$target" != "m6809" ]; then
    for bad_command in "''" "   " "'cc" 'cc\'; do
        if (
            cd "$work_dir"
            PATH="$tool_dir:$PATH" CC="$bad_command" "$nuocc" -c "$source"
        ) >/dev/null 2>&1; then
            echo "an invalid tool command was accepted" >&2
            exit 1
        fi
    done
fi

if [ "$target" = "m6809" ]; then
    output=$work_dir/program
    lwasm_log=$work_dir/lwasm-arguments
    lwasm_input=$work_dir/lwasm-input
    printf '%s\n' '--format=raw' '-o' "$output" '-' > "$expected"
    (
        cd "$work_dir"
        PATH="$tool_dir:$PATH" NUOCC_LWASM_LOG="$lwasm_log" \
            NUOCC_LWASM_STDIN="$lwasm_input" "$nuocc" -o "$output" "$source"
    )
    cmp -s "$expected" "$lwasm_log" || {
        echo "lwasm received different arguments" >&2
        exit 1
    }
    runtime=$source_dir/lib/6809/runtime.s
    runtime_size=$(wc -c < "$runtime" | tr -d ' ')
    dd if="$lwasm_input" of="$work_dir/runtime-prefix" bs=1 \
        count="$runtime_size" 2>/dev/null
    cmp -s "$runtime" "$work_dir/runtime-prefix" || {
        echo "lwasm input did not begin with the runtime" >&2
        exit 1
    }
    if [ "$(wc -c < "$lwasm_input")" -le "$runtime_size" ]; then
        echo "lwasm input held no generated code" >&2
        exit 1
    fi
    if (
        cd "$work_dir"
        PATH="$tool_dir:$PATH" NUOCC_LWASM_LOG="$lwasm_log" \
            NUOCC_LWASM_EXIT=6 "$nuocc" -o "$work_dir/failed" "$source"
    ) >/dev/null 2>&1; then
        echo "an lwasm failure was accepted" >&2
        exit 1
    fi

    failed_dir=$work_dir/lwasm-failure
    failed_source=$failed_dir/failed.c
    mkdir "$failed_dir"
    printf 'int main() { return(0); }\n' > "$failed_source"
    if (
        cd "$failed_dir"
        PATH="$tool_dir:$PATH" NUOCC_LWASM_LOG="$lwasm_log" \
            NUOCC_LWASM_EXIT=6 "$nuocc" -o "$failed_dir/program" \
            "$failed_source"
    ) >/dev/null 2>&1; then
        echo "an lwasm failure was accepted" >&2
        exit 1
    fi
    if [ -e "$failed_dir/failed$code_suffix" ] ||
       [ -e "$failed_dir/program" ]; then
        echo "an lwasm failure left output behind" >&2
        exit 1
    fi

    lwasm_only_dir=$work_dir/lwasm-only
    multi_input=$work_dir/multi-file-input
    multi_output=$work_dir/multi-file-program
    multi_first=$work_dir/multi_first.c
    multi_second=$work_dir/multi_second.c
    mkdir "$lwasm_only_dir"
    cp "$fake_lwasm" "$lwasm_only_dir/lwasm"
    printf 'char *first_text() { return("first"); }\n' > "$multi_first"
    printf 'char *second_text() { return("second"); }\n' > "$multi_second"
    (
        cd "$work_dir"
        PATH="$lwasm_only_dir:$system_path" \
            NUOCC_LWASM_LOG="$work_dir/multi-lwasm-arguments" \
            NUOCC_LWASM_STDIN="$multi_input" \
            "$nuocc" -o "$multi_output" "$multi_first" "$multi_second"
    )
    for name in multi_first multi_second; do
        if ! grep -Eq "^__str${name}_[0-9]+:" "$multi_input"; then
            echo "a string label was not scoped to $name" >&2
            exit 1
        fi
    done
    exit 0
fi

cc_log=$work_dir/cc-arguments
cc_expected=$work_dir/cc-expected
qbe_log=$work_dir/qbe-arguments
printf '%s\n' '-c' "$work_dir/$stem.s" '-o' "$work_dir/$stem.o" \
    > "$cc_expected"
(
    cd "$work_dir"
    PATH="$tool_dir:$PATH" CC="\"$fake_cc\"" NUOCC_CC_LOG="$cc_log" \
        NUOCC_QBE_LOG="$qbe_log" "$nuocc" -c "$source"
)
cmp -s "$cc_expected" "$cc_log" || {
    echo "the assembler received different arguments" >&2
    exit 1
}

printf 'preexisting assembly\n' > "$work_dir/$stem.s"
(
    cd "$work_dir"
    PATH="$tool_dir:$PATH" CC="\"$fake_cc\"" NUOCC_CC_LOG="$cc_log" \
        NUOCC_QBE_LOG="$qbe_log" "$nuocc" -c "$source"
)
if [ ! -f "$work_dir/$stem.s" ]; then
    echo "a preexisting assembly file was removed" >&2
    exit 1
fi

if [ "$target" = "qbe" ]; then
    printf '%s\n' '-o' "$work_dir/$stem.s" "$work_dir/$stem.q" \
        > "$expected"
    cmp -s "$expected" "$qbe_log" || {
        echo "qbe received different arguments" >&2
        exit 1
    }
fi

link_output=$work_dir/program
link_expected=$work_dir/link-expected
printf '%s\n' '-o' "$link_output" "$work_dir/$stem.o" \
    "$source_dir/lib/printint.c" > "$link_expected"
(
    cd "$work_dir"
    PATH="$tool_dir:$PATH" CC="\"$fake_cc\"" NUOCC_CC_LOG="$cc_log" \
        NUOCC_QBE_LOG="$qbe_log" "$nuocc" -o "$link_output" "$source"
)
cmp -s "$link_expected" "$cc_log" || {
    echo "the linker received different arguments" >&2
    exit 1
}
if [ "$target" = "qbe" ]; then
    printf '%s\n' '-o' "$work_dir/$stem.s" "$work_dir/$stem.q" \
        > "$expected"
    cmp -s "$expected" "$qbe_log" || {
        echo "qbe did not produce the link input" >&2
        exit 1
    }
    if (
        cd "$work_dir"
        PATH="$tool_dir:$PATH" CC="\"$fake_cc\"" \
            NUOCC_QBE_EXIT=5 "$nuocc" -c "$source"
    ) >/dev/null 2>&1; then
        echo "a qbe failure was accepted" >&2
        exit 1
    fi
fi

failed_dir=$work_dir/assembler-failure
failed_source=$failed_dir/failed.c
mkdir "$failed_dir"
printf 'int main() { return(0); }\n' > "$failed_source"
if (
    cd "$failed_dir"
    PATH="$tool_dir:$PATH" CC="\"$fake_cc\"" \
        NUOCC_CC_LOG="$work_dir/failed-cc-arguments" \
        NUOCC_CC_EXIT=7 NUOCC_QBE_LOG="$work_dir/failed-qbe-arguments" \
        NUOCC_QBE_EXIT=0 "$nuocc" -c "$failed_source"
) >/dev/null 2>&1; then
    echo "an assembler failure was accepted" >&2
    exit 1
fi
for failed in "$failed_dir/failed.q" "$failed_dir/failed.s" \
              "$failed_dir/failed.o"; do
    if [ -e "$failed" ]; then
        echo "an assembler failure left an intermediate behind" >&2
        exit 1
    fi
done

link_dir=$work_dir/link-failure
link_source=$link_dir/failed.c
link_output=$link_dir/program
mkdir "$link_dir"
printf 'int main() { return(0); }\n' > "$link_source"
if (
    cd "$link_dir"
    PATH="$tool_dir:$PATH" CC="\"$fake_cc\"" \
        NUOCC_CC_LOG="$work_dir/link-failure-arguments" \
        NUOCC_CC_FAIL_LINK=1 NUOCC_QBE_LOG="$work_dir/link-qbe-arguments" \
        NUOCC_QBE_EXIT=0 "$nuocc" -o "$link_output" "$link_source"
) >/dev/null 2>&1; then
    echo "a link failure was accepted" >&2
    exit 1
fi
for failed in "$link_dir/failed.q" "$link_dir/failed.s" \
              "$link_dir/failed.o" "$link_output"; do
    if [ -e "$failed" ]; then
        echo "a link failure left generated output behind" >&2
        exit 1
    fi
done

ccache_dir=$work_dir/ccache-path
quoted_cc_dir="$work_dir/compiler path"
mkdir "$ccache_dir" "$quoted_cc_dir"
cat > "$ccache_dir/ccache" <<'SCRIPT'
#!/bin/sh
exec "$@"
SCRIPT
cp "$fake_cc" "$quoted_cc_dir/cc"
chmod 700 "$ccache_dir/ccache" "$quoted_cc_dir/cc"
(
    cd "$work_dir"
    PATH="$ccache_dir:$tool_dir:$PATH" \
        CC="ccache '$quoted_cc_dir/cc'" NUOCC_CC_LOG="$cc_log" \
        "$nuocc" -c "$source"
)
cmp -s "$cc_expected" "$cc_log" || {
    echo "the wrapped compiler received different arguments" >&2
    exit 1
}

newline='
'
continued_cc="\"$fake_cc\"\\$newline"
(
    cd "$work_dir"
    PATH="$tool_dir:$PATH" CC="$continued_cc" \
        NUOCC_CC_LOG="$cc_log" "$nuocc" -c "$source"
)
cmp -s "$cc_expected" "$cc_log" || {
    echo "a continued command was not joined" >&2
    exit 1
}

if (
    cd "$work_dir"
    PATH="$tool_dir:$PATH" CC="\"$fake_cc\"" NUOCC_CC_LOG="$cc_log" \
        NUOCC_CC_EXIT=8 "$nuocc" -c "$source"
) >/dev/null 2>&1; then
    echo "an assembler failure was accepted" >&2
    exit 1
fi
