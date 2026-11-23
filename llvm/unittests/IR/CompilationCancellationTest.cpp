//===- CompilationCancellationTest.cpp - Stopping the legacy PM -----------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Fork-only (swifthost); see llvm/IR/CompilationCancellation.h.
//
//===----------------------------------------------------------------------===//

#include "llvm/IR/CompilationCancellation.h"
#include "llvm/AsmParser/Parser.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/LegacyPassManager.h"
#include "llvm/IR/Module.h"
#include "llvm/Pass.h"
#include "llvm/Support/SourceMgr.h"
#include "gtest/gtest.h"

using namespace llvm;

namespace {

// Counts the functions it runs on and sets Flag (if any) on the CancelAt-th.
struct CountingFunctionPass : public FunctionPass {
  static char ID;
  unsigned &Runs;
  std::atomic<bool> *Flag;
  unsigned CancelAt;
  CountingFunctionPass(unsigned &Runs, std::atomic<bool> *Flag = nullptr,
                       unsigned CancelAt = 0)
      : FunctionPass(ID), Runs(Runs), Flag(Flag), CancelAt(CancelAt) {}
  bool runOnFunction(Function &) override {
    if (++Runs == CancelAt)
      Flag->store(true);
    return false;
  }
};
char CountingFunctionPass::ID = 0;

struct CountingModulePass : public ModulePass {
  static char ID;
  unsigned &Runs;
  CountingModulePass(unsigned &Runs) : ModulePass(ID), Runs(Runs) {}
  bool runOnModule(Module &) override {
    ++Runs;
    return false;
  }
};
char CountingModulePass::ID = 0;

std::unique_ptr<Module> makeModule(LLVMContext &Ctx) {
  SMDiagnostic Err;
  std::unique_ptr<Module> M = parseAssemblyString(R"(
    define void @f0() { ret void }
    define void @f1() { ret void }
    define void @f2() { ret void }
    define void @f3() { ret void }
  )",
                                                  Err, Ctx);
  EXPECT_TRUE(M);
  return M;
}

TEST(CompilationCancellationTest, StopsLegacyPassManager) {
  LLVMContext Ctx;
  std::unique_ptr<Module> M = makeModule(Ctx);
  std::atomic<bool> Flag{false};
  unsigned A = 0, B = 0, Mod = 0;
  legacy::PassManager PM;
  PM.add(new CountingFunctionPass(A, &Flag, 2));
  PM.add(new CountingFunctionPass(B));
  PM.add(new CountingModulePass(Mod));
  {
    CancellationScope Scope(Ctx, &Flag);
    EXPECT_FALSE(isCancellationRequested(Ctx));
    PM.run(*M);
    EXPECT_TRUE(isCancellationRequested(Ctx));
  }
  // f0: both passes; f1: the first pass sets the flag, the second does not
  // run; f2, f3 and the module pass do not run.
  EXPECT_EQ(A, 2u);
  EXPECT_EQ(B, 1u);
  EXPECT_EQ(Mod, 0u);
  // The scope detached the flag.
  EXPECT_FALSE(isCancellationRequested(Ctx));
}

TEST(CompilationCancellationTest, OnlyAffectsItsContext) {
  LLVMContext Ctx1, Ctx2;
  std::unique_ptr<Module> M2 = makeModule(Ctx2);
  std::atomic<bool> Flag{true};
  CancellationScope Scope(Ctx1, &Flag);
  EXPECT_TRUE(isCancellationRequested(Ctx1));
  EXPECT_FALSE(isCancellationRequested(Ctx2));
  unsigned A = 0, Mod = 0;
  legacy::PassManager PM;
  PM.add(new CountingFunctionPass(A));
  PM.add(new CountingModulePass(Mod));
  PM.run(*M2);
  EXPECT_EQ(A, 4u);
  EXPECT_EQ(Mod, 1u);
}

} // namespace
