#include "BranchToSelect.h"

#include "llvm/IR/Instruction.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Value.h"
#include "llvm/IR/PassManager.h"

#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"

#include "llvm/Support/Debug.h"
#include "llvm/Support/raw_ostream.h"

#include "llvm/IR/Dominators.h" 
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IntrinsicInst.h"

using namespace llvm;

#define DEBUG_TYPE "branch-to-select"

// Pomoćne funkcije
static bool isTriviallyMovable(Instruction *I) {
    return isa<BinaryOperator>(I) || isa<CastInst>(I) || isa<CmpInst>(I);
}

static bool hasSideEffects(Instruction *I) {
    if (I->mayWriteToMemory() || I->mayReadFromMemory()) return true;
    if (I->isTerminator()) return true;
    if (isa<CallInst>(I) || isa<InvokeInst>(I)) return true;
    return false;
}

static bool operandDominatesMerge(Value *V, DominatorTree &DT, BasicBlock *MergeBB) {
    if (!V) return false;
    if (isa<Constant>(V) || isa<Argument>(V) || isa<GlobalValue>(V))
        return true;
    if (Instruction *I = dyn_cast<Instruction>(V)) {
        return DT.dominates(I, MergeBB);
    }
    return false;
}

// glavna logika passa
PreservedAnalyses BranchToSelectPass::run(Function &F, FunctionAnalysisManager &FAM) {
    bool Changed = false;
    SmallVector<Instruction*, 8> ToErase;
    auto &DT = FAM.getResult<DominatorTreeAnalysis>(F);

// prolazak kroz basic blokove
    for (BasicBlock &BB : F) {
        auto *BI = dyn_cast<BranchInst>(BB.getTerminator());
        // nastvljamo samo sa uslovnim grananjem
        if (!BI || !BI->isConditional()) continue;

        Value *Cond = BI->getCondition();
        BasicBlock *ThenBB = BI->getSuccessor(0);
        BasicBlock *ElseBB = BI->getSuccessor(1);

        auto *TBr = dyn_cast<BranchInst>(ThenBB->getTerminator());
        auto *EBr = dyn_cast<BranchInst>(ElseBB->getTerminator());
        if (!TBr || !EBr || !TBr->isUnconditional() || !EBr->isUnconditional())
            continue;
        BasicBlock *MergeBB = TBr->getSuccessor(0);
        // utvrdjujemo da li oba idu u isti merge blok
        if (MergeBB != EBr->getSuccessor(0)) continue;

        if(llvm::pred_size(MergeBB) != 2) continue;


        SmallVector<PHINode*, 8> PhisToProcess;
        for (Instruction &I : *MergeBB) {
            if (auto *PN = dyn_cast<PHINode>(&I)) {
                bool hasThen = false, hasElse = false;
                for (unsigned i = 0; i < PN->getNumIncomingValues(); ++i) {
                    if (PN->getIncomingBlock(i) == ThenBB) hasThen = true;
                    if (PN->getIncomingBlock(i) == ElseBB) hasElse = true;
                }
                if (hasThen && hasElse) {
                    PhisToProcess.push_back(PN);
                 }
            }
        }
        if (PhisToProcess.empty()) continue;

        for (PHINode *Phi : PhisToProcess) {
            Value *ThenVal = Phi->getIncomingValueForBlock(ThenBB);
            Value *ElseVal = Phi->getIncomingValueForBlock(ElseBB);

            if (!ThenVal || !ElseVal) continue;

            Instruction *ThenInst = dyn_cast<Instruction>(ThenVal);
            Instruction *ElseInst = dyn_cast<Instruction>(ElseVal);

            // proveravamo da li je ok za premestanje
            bool thenOK = isa<Constant>(ThenVal) ||
                        (ThenInst && isTriviallyMovable(ThenInst) && !hasSideEffects(ThenInst) && ThenInst->hasOneUse());
            bool elseOK = isa<Constant>(ElseVal) ||
                        (ElseInst && isTriviallyMovable(ElseInst) && !hasSideEffects(ElseInst) && ElseInst->hasOneUse());

            if (!thenOK || !elseOK) continue;

            // provera dominicaju operanada
            bool operandsOK = true;
            if (ThenInst) {
                for (Use &U : ThenInst->operands()) {
                    if (!operandDominatesMerge(U.get(), DT, MergeBB)) { operandsOK = false; break; }
                }
            }
            if (ElseInst && operandsOK) {
                for (Use &U : ElseInst->operands()) {
                    if (!operandDominatesMerge(U.get(), DT, MergeBB)) { operandsOK = false; break; }
                }
            }
            if (!operandsOK) {
                LLVM_DEBUG(dbgs() << "[BranchToSelect] skip: operands do not dominate MergeBB\n");
                continue;
            }

            IRBuilder<> B(&*MergeBB->getFirstInsertionPt());
            Value *NewThenVal = ThenVal;
            Value *NewElseVal = ElseVal;

            if (ThenInst) {
                auto *Cloned = ThenInst->clone();
                MergeBB->getInstList().insert(MergeBB->getFirstInsertionPt(), Cloned);
                NewThenVal = Cloned;
                ToErase.push_back(ThenInst);
            }
            if (ElseInst) {
                auto *Cloned = ElseInst->clone();
                MergeBB->getInstList().insert(MergeBB->getFirstInsertionPt(), Cloned);
                NewElseVal = Cloned;
                ToErase.push_back(ElseInst);
            }

            // zamenjujemo phi sa select
            Value *Sel = B.CreateSelect(Cond, NewThenVal, NewElseVal, "branch_to_select");
            Phi->replaceAllUsesWith(Sel);
            ToErase.push_back(Phi);

            LLVM_DEBUG(dbgs() << "zamenjeno PHI sa select\n");
            Changed = true;
        }
    }
    // brisanje
    for (Instruction *I : ToErase)
        if (I->use_empty()) I->eraseFromParent();

    return Changed ? PreservedAnalyses::none() : PreservedAnalyses::all();
}

// registracija plugina
extern "C" LLVM_ATTRIBUTE_WEAK ::llvm::PassPluginLibraryInfo llvmGetPassPluginInfo() {
    return {LLVM_PLUGIN_API_VERSION, "BranchToSelectPass", "0.1",
        [](llvm::PassBuilder &PB) {
            PB.registerPipelineParsingCallback(
                [](llvm::StringRef Name,
                   llvm::FunctionPassManager &FPM,
                   llvm::ArrayRef<llvm::PassBuilder::PipelineElement>) {
                    if (Name == "branch-to-select") {
                        FPM.addPass(BranchToSelectPass());
                        return true;
                    }
                    return false;
                });
        }};
}

