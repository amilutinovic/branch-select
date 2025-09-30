#pragma once

#include "llvm/IR/PassManager.h"

struct BranchToSelectPass : public llvm::PassInfoMixin<BranchToSelectPass> {
    llvm::PreservedAnalyses run(llvm::Function &F, llvm::FunctionAnalysisManager &FAM);
};


