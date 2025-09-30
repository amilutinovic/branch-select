#!/usr/bin/env bash

TEST_DIR="./tests"
BUILD_DIR="./build"
PASS_LIB="$BUILD_DIR/BranchToSelectPass.so"

if [ ! -f "$PASS_LIB" ]; then
    echo "no plugin: $PASS_LIB"
    exit 1
fi

for src in "$TEST_DIR"/*.c; do
    base=$(basename "$src" .c)

    echo "test: $src"

    ll_file="$TEST_DIR/${base}.ll"
    noptnone_file="$TEST_DIR/${base}_nooptnone.ll"
    mem2reg_file="$TEST_DIR/${base}_mem2reg.ll"
    opt_file="$TEST_DIR/${base}_opt.ll"

    # clang -O0 -> .ll
    clang -S -emit-llvm -O0 "$src" -o "$ll_file"
    if [ $? -ne 0 ]; then
        echo "clang error $src"
        continue
    fi

    # remove optnone
    sed -E 's/\boptnone\b//g' "$ll_file" > "$noptnone_file"

    # mem2reg
    opt -mem2reg "$noptnone_file" -S -o "$mem2reg_file"
    if [ $? -ne 0 ]; then
        echo "mem2reg error $noptnone_file"
        continue
    fi

    # pass
    opt -load-pass-plugin="$PASS_LIB" -passes=branch-to-select \
        -S "$mem2reg_file" -o "$opt_file"
    if [ $? -ne 0 ]; then
        echo "opt error $mem2reg_file"
        continue
    fi

    # cleanup
    rm -f "$noptnone_file"
done
