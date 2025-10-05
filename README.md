# BranchToSelect LLVM Pass

**BranchToSelectPass** is an LLVM optimization pass that transforms simple **if-else branches with PHI nodes** into **select instructions**, when it is safe to do so.  

The goal is to **reduce unnecessary basic blocks and branches**, simplify control flow, and enable further compiler optimizations.

## Key Features

- Detects `if-else → merge` patterns in LLVM IR.
- Replaces PHI nodes with `select` instructions for trivial, side-effect-free values.
- Ensures correctness by checking dominance of operands and single-use instructions.
- Simplifies the IR, reduces branching, and can improve performance.

## Setup & Compilation

1. **Build your pass**:

```bash
mkdir -p build
cd build
cmake ..
make
```

This generates `BranchToSelectPass.so` in the `build` directory.

2. **Install dependencies**:
   Make sure `clang` and `llvm-opt` from LLVM 14 are available in your PATH.

## Running Tests

All test `.c` files are located in the `tests/` directory. Each test will be processed through the following steps:

1. Compile C to LLVM IR with no optimizations:

```bash
clang -S -emit-llvm -O0 tests/0N_test.c -o tests/0N_test.ll
```

2. Remove the `optnone` attribute from the `.ll` file:

```bash
sed -E 's/\boptnone\b//g' tests/0N_test.ll > tests/0N_test_nooptnone.ll
```

3. Promote memory to registers (mem2reg):

```bash
opt -mem2reg tests/0N_test_nooptnone.ll -S -o tests/0N_test_mem2reg.ll
```

4. Run BranchToSelect pass:

```bash
opt -load-pass-plugin=build/BranchToSelectPass.so -passes=branch-to-select \
    -S tests/0N_test_mem2reg.ll -o tests/0N_test_opt.ll
```

After this, `0N_test_mem2reg.ll` contains the mem2reg-transformed IR, and `0N_test_opt.ll` contains the IR after applying pass.

## Running the Test Script

Make sure the pass has been compiled and the plugin `.so` exists at `build/BranchToSelectPass.so`.

```bash
chmod +x run_tests.sh
./run_tests.sh
```
# Authors
Katarina Marčetić 214/2021 \
Anja Milutinović 235/2021